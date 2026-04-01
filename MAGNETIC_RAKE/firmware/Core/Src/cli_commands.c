#define EMBEDDED_CLI_IMPL
#include "cli_commands.h"
#include "embedded_cli.h"
#include "usb_cdc.h"
#include "sensor_scan.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ── CLI instance storage ──────────────────────────────────────────── */
#define CLI_BUFFER_SIZE   1024
#define CLI_RX_BUF_SIZE    64
#define CLI_CMD_BUF_SIZE   64
#define CLI_MAX_BINDINGS   10

static EmbeddedCli *cli;

CLI_UINT cli_buffer[BYTES_TO_CLI_UINTS(
    CLI_BUFFER_SIZE + CLI_RX_BUF_SIZE + CLI_CMD_BUF_SIZE +
    CLI_MAX_BINDINGS * (sizeof(CliCommandBinding) + sizeof(void *))
)];

/* ── Calibration state machine ─────────────────────────────────────── */
typedef enum {
    CAL_IDLE,
    CAL_WAIT_ZERO,
    CAL_RUNNING_ZERO,
    CAL_WAIT_FWD,
    CAL_RUNNING_FWD,
    CAL_WAIT_REV,
    CAL_RUNNING_REV,
    CAL_DONE
} CalState_t;

static volatile CalState_t cal_state = CAL_IDLE;
static float cal_helm_field = CAL_HELM_FIELD_UT;

/* Temporary storage for zero-current and forward means during calibration */
static float cal_zero_bx[NUM_SENSORS];
static float cal_zero_by[NUM_SENSORS];
static float cal_zero_bz[NUM_SENSORS];
static uint16_t cal_zero_valid[NUM_SENSORS];

static float cal_fwd_bx[NUM_SENSORS];
static float cal_fwd_by[NUM_SENSORS];
static float cal_fwd_bz[NUM_SENSORS];

/* ── Format helper ─────────────────────────────────────────────────── */
static char fmt_buf[256];

static void cli_print(const char *str)
{
    USB_CDC_SendString(str);
}

/* ── CLI write callback (embedded-cli → USB) ───────────────────────── */
static void cli_write_char(EmbeddedCli *embeddedCli, char c)
{
    (void)embeddedCli;
    USB_CDC_SendBytes((const uint8_t *)&c, 1);
}

/* ── Command: ping ─────────────────────────────────────────────────── */
static void cmd_ping(EmbeddedCli *embeddedCli, char *args, void *context)
{
    (void)embeddedCli;
    (void)args;
    (void)context;
    cli_print("PONG\r\n");
}

/* ── Command: diag ─────────────────────────────────────────────────── */
static void cmd_diag(EmbeddedCli *embeddedCli, char *args, void *context)
{
    (void)embeddedCli;
    (void)args;
    (void)context;
    SensorScan_Diag();
}

/* ── Command: start <n> ────────────────────────────────────────────── */
static void cmd_start(EmbeddedCli *embeddedCli, char *args, void *context)
{
    (void)embeddedCli;
    (void)context;

    uint16_t num_reps = 1;
    if (args != NULL)
    {
        const char *arg = embeddedCliGetToken(args, 1);
        if (arg != NULL)
        {
            num_reps = (uint16_t)atoi(arg);
        }
    }
    if (num_reps == 0) num_reps = 1;

    snprintf(fmt_buf, sizeof(fmt_buf), "RUN_START,%u\r\n", num_reps);
    cli_print(fmt_buf);

    SensorReading_t readings[NUM_SENSORS];

    for (uint16_t rep = 0; rep < num_reps; rep++)
    {
        snprintf(fmt_buf, sizeof(fmt_buf), "SCAN_START,%u\r\n", rep);
        cli_print(fmt_buf);

        SensorScan_ReadAll(readings, NUM_SENSORS);

        for (uint8_t i = 0; i < NUM_SENSORS; i++)
        {
            const SensorInfo_t *s = &sensor_table[i];
            float mag = sqrtf(readings[i].bx_uT * readings[i].bx_uT +
                              readings[i].by_uT * readings[i].by_uT +
                              readings[i].bz_uT * readings[i].bz_uT);
            (void)mag;
            snprintf(fmt_buf, sizeof(fmt_buf),
                "DATA,%u,%u,%s,%u,%.4f,%.4f,%.4f,%.1f,%.3f,%.3f,%.3f,%.2f,%u\r\n",
                rep, i, s->designator, s->ring,
                s->x_mm, s->y_mm, s->r_mm, s->theta_deg,
                readings[i].bx_uT, readings[i].by_uT, readings[i].bz_uT,
                readings[i].temp_C, readings[i].valid);
            cli_print(fmt_buf);
        }

        snprintf(fmt_buf, sizeof(fmt_buf), "SCAN_END,%u\r\n", rep);
        cli_print(fmt_buf);
    }

    snprintf(fmt_buf, sizeof(fmt_buf), "RUN_COMPLETE,%u\r\n", num_reps);
    cli_print(fmt_buf);
}

/* ── Command: cal [field_uT] ───────────────────────────────────────── */
static void cmd_cal(EmbeddedCli *embeddedCli, char *args, void *context)
{
    (void)embeddedCli;
    (void)context;

    if (cal_state != CAL_IDLE)
    {
        cli_print("ERR: calibration already in progress\r\n");
        return;
    }

    cal_helm_field = CAL_HELM_FIELD_UT;
    if (args != NULL)
    {
        const char *arg = embeddedCliGetToken(args, 1);
        if (arg != NULL)
        {
            float val = (float)atof(arg);
            if (val > 0.0f)
                cal_helm_field = val;
        }
    }

    snprintf(fmt_buf, sizeof(fmt_buf), "CAL_HELM_FIELD,%.1f\r\n", cal_helm_field);
    cli_print(fmt_buf);

    cal_state = CAL_WAIT_ZERO;
    cli_print("CAL_READY_ZERO\r\n");
}

/* ── Command: cal_go ───────────────────────────────────────────────── */
static void cmd_cal_go(EmbeddedCli *embeddedCli, char *args, void *context)
{
    (void)embeddedCli;
    (void)args;
    (void)context;

    SensorReading_t readings[NUM_SENSORS];
    CalibrationData_t *cal = SensorScan_GetCalData();

    /* ── Stage 1: Zero-current baseline ────────────────────────────── */
    if (cal_state == CAL_WAIT_ZERO)
    {
        cal_state = CAL_RUNNING_ZERO;
        memset(cal, 0, sizeof(*cal));
        memset(cal_zero_bx, 0, sizeof(cal_zero_bx));
        memset(cal_zero_by, 0, sizeof(cal_zero_by));
        memset(cal_zero_bz, 0, sizeof(cal_zero_bz));
        memset(cal_zero_valid, 0, sizeof(cal_zero_valid));

        float sum_bx[NUM_SENSORS] = {0};
        float sum_by[NUM_SENSORS] = {0};
        float sum_bz[NUM_SENSORS] = {0};
        uint16_t valid[NUM_SENSORS] = {0};

        for (uint16_t r = 0; r < CAL_REPS_ZERO; r++)
        {
            SensorScan_ReadAll(readings, NUM_SENSORS);
            for (uint8_t i = 0; i < NUM_SENSORS; i++)
            {
                if (readings[i].valid)
                {
                    sum_bx[i] += readings[i].bx_uT;
                    sum_by[i] += readings[i].by_uT;
                    sum_bz[i] += readings[i].bz_uT;
                    valid[i]++;
                }
            }
        }

        for (uint8_t i = 0; i < NUM_SENSORS; i++)
        {
            if (valid[i] > 0)
            {
                cal_zero_bx[i] = sum_bx[i] / (float)valid[i];
                cal_zero_by[i] = sum_by[i] / (float)valid[i];
                cal_zero_bz[i] = sum_bz[i] / (float)valid[i];
            }
            cal_zero_valid[i] = valid[i];
        }

        cal_state = CAL_WAIT_FWD;
        cli_print("CAL_READY_FWD\r\n");
    }
    /* ── Stage 2: Forward-current scans ────────────────────────────── */
    else if (cal_state == CAL_WAIT_FWD)
    {
        cal_state = CAL_RUNNING_FWD;
        memset(cal_fwd_bx, 0, sizeof(cal_fwd_bx));
        memset(cal_fwd_by, 0, sizeof(cal_fwd_by));
        memset(cal_fwd_bz, 0, sizeof(cal_fwd_bz));

        float sum_bx[NUM_SENSORS] = {0};
        float sum_by[NUM_SENSORS] = {0};
        float sum_bz[NUM_SENSORS] = {0};
        float sum_mag[NUM_SENSORS] = {0};
        uint16_t valid[NUM_SENSORS] = {0};

        for (uint16_t r = 0; r < CAL_REPS_PER_DIR; r++)
        {
            SensorScan_ReadAll(readings, NUM_SENSORS);
            for (uint8_t i = 0; i < NUM_SENSORS; i++)
            {
                if (readings[i].valid)
                {
                    sum_bx[i]  += readings[i].bx_uT;
                    sum_by[i]  += readings[i].by_uT;
                    sum_bz[i]  += readings[i].bz_uT;
                    sum_mag[i] += sqrtf(readings[i].bx_uT * readings[i].bx_uT +
                                        readings[i].by_uT * readings[i].by_uT +
                                        readings[i].bz_uT * readings[i].bz_uT);
                    valid[i]++;
                }
            }
        }

        for (uint8_t i = 0; i < NUM_SENSORS; i++)
        {
            if (valid[i] > 0)
            {
                cal_fwd_bx[i] = sum_bx[i] / (float)valid[i];
                cal_fwd_by[i] = sum_by[i] / (float)valid[i];
                cal_fwd_bz[i] = sum_bz[i] / (float)valid[i];
                cal->sensors[i].mean_fwd_mag_uT = sum_mag[i] / (float)valid[i];
            }
            cal->sensors[i].valid_fwd = valid[i];
        }

        cal_state = CAL_WAIT_REV;
        cli_print("CAL_READY_REV\r\n");
    }
    /* ── Stage 3: Reverse-current scans + compute gain ─────────────── */
    else if (cal_state == CAL_WAIT_REV)
    {
        cal_state = CAL_RUNNING_REV;

        float rev_sum_bx[NUM_SENSORS] = {0};
        float rev_sum_by[NUM_SENSORS] = {0};
        float rev_sum_bz[NUM_SENSORS] = {0};
        float rev_sum_mag[NUM_SENSORS] = {0};
        uint16_t rev_valid[NUM_SENSORS] = {0};

        for (uint16_t r = 0; r < CAL_REPS_PER_DIR; r++)
        {
            SensorScan_ReadAll(readings, NUM_SENSORS);
            for (uint8_t i = 0; i < NUM_SENSORS; i++)
            {
                if (readings[i].valid)
                {
                    rev_sum_bx[i]  += readings[i].bx_uT;
                    rev_sum_by[i]  += readings[i].by_uT;
                    rev_sum_bz[i]  += readings[i].bz_uT;
                    rev_sum_mag[i] += sqrtf(readings[i].bx_uT * readings[i].bx_uT +
                                            readings[i].by_uT * readings[i].by_uT +
                                            readings[i].bz_uT * readings[i].bz_uT);
                    rev_valid[i]++;
                }
            }
        }

        float two_field = 2.0f * cal_helm_field;

        for (uint8_t i = 0; i < NUM_SENSORS; i++)
        {
            float mean_rev_bx = 0, mean_rev_by = 0, mean_rev_bz = 0;
            if (rev_valid[i] > 0)
            {
                mean_rev_bx = rev_sum_bx[i] / (float)rev_valid[i];
                mean_rev_by = rev_sum_by[i] / (float)rev_valid[i];
                mean_rev_bz = rev_sum_bz[i] / (float)rev_valid[i];
                cal->sensors[i].mean_rev_mag_uT = rev_sum_mag[i] / (float)rev_valid[i];
            }
            cal->sensors[i].valid_rev = rev_valid[i];
            cal->sensors[i].valid_zero = cal_zero_valid[i];

            /* Gain: m = (mean_fwd - mean_rev) / (2 * B_helm) */
            cal->sensors[i].gain_x = (cal_fwd_bx[i] - mean_rev_bx) / two_field;
            cal->sensors[i].gain_y = (cal_fwd_by[i] - mean_rev_by) / two_field;
            cal->sensors[i].gain_z = (cal_fwd_bz[i] - mean_rev_bz) / two_field;

            /* Offset: lab ambient from zero-current step */
            cal->sensors[i].offset_bx_uT = cal_zero_bx[i];
            cal->sensors[i].offset_by_uT = cal_zero_by[i];
            cal->sensors[i].offset_bz_uT = cal_zero_bz[i];
            cal->sensors[i].offset_mag_uT = sqrtf(
                cal_zero_bx[i] * cal_zero_bx[i] +
                cal_zero_by[i] * cal_zero_by[i] +
                cal_zero_bz[i] * cal_zero_bz[i]);

            /* Applied field from magnitude */
            cal->sensors[i].applied_field_uT =
                (cal->sensors[i].mean_fwd_mag_uT - cal->sensors[i].mean_rev_mag_uT) / 2.0f;
        }

        cal->magic = CAL_MAGIC;
        cal->timestamp = HAL_GetTick();
        cal->reps_per_direction = CAL_REPS_PER_DIR;

        cli_print("CAL_COMPLETE\r\n");

        for (uint8_t i = 0; i < NUM_SENSORS; i++)
        {
            snprintf(fmt_buf, sizeof(fmt_buf),
                "CAL_OFFSET,%u,%s,%.6f,%.6f,%.6f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%u,%u,%u\r\n",
                i, sensor_table[i].designator,
                cal->sensors[i].gain_x,
                cal->sensors[i].gain_y,
                cal->sensors[i].gain_z,
                cal->sensors[i].offset_bx_uT,
                cal->sensors[i].offset_by_uT,
                cal->sensors[i].offset_bz_uT,
                cal->sensors[i].offset_mag_uT,
                cal->sensors[i].mean_fwd_mag_uT,
                cal->sensors[i].mean_rev_mag_uT,
                cal->sensors[i].applied_field_uT,
                cal->sensors[i].valid_zero,
                cal->sensors[i].valid_fwd,
                cal->sensors[i].valid_rev);
            cli_print(fmt_buf);
        }

        cal_state = CAL_IDLE;
    }
    else
    {
        cli_print("ERR: run 'cal' first\r\n");
    }
}

/* ── Command: zero [n] ─────────────────────────────────────────────── */
static void cmd_zero(EmbeddedCli *embeddedCli, char *args, void *context)
{
    (void)embeddedCli;
    (void)context;

    uint16_t num_reps = 100;
    if (args != NULL)
    {
        const char *arg = embeddedCliGetToken(args, 1);
        if (arg != NULL)
        {
            num_reps = (uint16_t)atoi(arg);
        }
    }
    if (num_reps == 0) num_reps = 100;

    AmbientZero_t *az = SensorScan_GetAmbientZero();
    memset(az, 0, sizeof(*az));

    float sum_bx[NUM_SENSORS] = {0};
    float sum_by[NUM_SENSORS] = {0};
    float sum_bz[NUM_SENSORS] = {0};
    uint16_t valid[NUM_SENSORS] = {0};
    SensorReading_t readings[NUM_SENSORS];

    snprintf(fmt_buf, sizeof(fmt_buf), "ZERO_START,%u\r\n", num_reps);
    cli_print(fmt_buf);

    for (uint16_t r = 0; r < num_reps; r++)
    {
        SensorScan_ReadAll(readings, NUM_SENSORS);
        for (uint8_t i = 0; i < NUM_SENSORS; i++)
        {
            if (readings[i].valid)
            {
                sum_bx[i] += readings[i].bx_uT;
                sum_by[i] += readings[i].by_uT;
                sum_bz[i] += readings[i].bz_uT;
                valid[i]++;
            }
        }
    }

    for (uint8_t i = 0; i < NUM_SENSORS; i++)
    {
        if (valid[i] > 0)
        {
            az->bx_uT[i] = sum_bx[i] / (float)valid[i];
            az->by_uT[i] = sum_by[i] / (float)valid[i];
            az->bz_uT[i] = sum_bz[i] / (float)valid[i];
        }
        az->valid[i] = valid[i];
    }

    az->magic = ZERO_MAGIC;
    az->timestamp = HAL_GetTick();
    az->reps = num_reps;

    cli_print("ZERO_COMPLETE\r\n");

    for (uint8_t i = 0; i < NUM_SENSORS; i++)
    {
        snprintf(fmt_buf, sizeof(fmt_buf),
            "ZERO_OFFSET,%u,%.3f,%.3f,%.3f,%u\r\n",
            i, az->bx_uT[i], az->by_uT[i], az->bz_uT[i], az->valid[i]);
        cli_print(fmt_buf);
    }
}

/* ── Command: correct on|off ───────────────────────────────────────── */
static void cmd_correct(EmbeddedCli *embeddedCli, char *args, void *context)
{
    (void)embeddedCli;
    (void)context;

    if (args == NULL)
    {
        snprintf(fmt_buf, sizeof(fmt_buf), "CORRECT,%s\r\n",
                 SensorScan_IsCorrectEnabled() ? "ON" : "OFF");
        cli_print(fmt_buf);
        return;
    }

    const char *arg = embeddedCliGetToken(args, 1);
    if (arg != NULL && strcmp(arg, "on") == 0)
    {
        SensorScan_SetCorrectEnabled(1);
        cli_print("CORRECT,ON\r\n");
    }
    else if (arg != NULL && strcmp(arg, "off") == 0)
    {
        SensorScan_SetCorrectEnabled(0);
        cli_print("CORRECT,OFF\r\n");
    }
    else
    {
        cli_print("Usage: correct on|off\r\n");
    }
}

/* ── Command: regcheck ──────────────────────────────────────────────── */
static void cmd_regcheck(EmbeddedCli *embeddedCli, char *args, void *context)
{
    (void)embeddedCli;
    (void)context;

    /* Optional arg: "all" to report OK entries too, default errors-only */
    uint8_t report_all = 0;
    if (args != NULL)
    {
        const char *arg = embeddedCliGetToken(args, 1);
        if (arg != NULL && strcmp(arg, "all") == 0)
            report_all = 1;
    }

    uint8_t errors = SensorScan_RegCheck(report_all);
    if (errors == 0)
        cli_print("All registers verified OK\r\n");
    else
    {
        snprintf(fmt_buf, sizeof(fmt_buf), "ERR: %u register mismatches found\r\n", errors);
        cli_print(fmt_buf);
    }
}

/* ── Init / Process ────────────────────────────────────────────────── */

void CLI_Init(void)
{
    EmbeddedCliConfig *config = embeddedCliDefaultConfig();
    config->cliBuffer        = cli_buffer;
    config->cliBufferSize    = CLI_BUFFER_SIZE;
    config->rxBufferSize     = CLI_RX_BUF_SIZE;
    config->cmdBufferSize    = CLI_CMD_BUF_SIZE;
    config->maxBindingCount  = CLI_MAX_BINDINGS;
    config->historyBufferSize = 0;
    config->enableAutoComplete = false;

    cli = embeddedCliNew(config);
    if (cli == NULL) return;

    cli->writeChar = cli_write_char;

    embeddedCliAddBinding(cli, (CliCommandBinding){
        .name = "ping",
        .help = "Respond with PONG",
        .tokenizeArgs = false,
        .context = NULL,
        .binding = cmd_ping
    });
    embeddedCliAddBinding(cli, (CliCommandBinding){
        .name = "diag",
        .help = "SPI diagnostic for sensor 0",
        .tokenizeArgs = false,
        .context = NULL,
        .binding = cmd_diag
    });
    embeddedCliAddBinding(cli, (CliCommandBinding){
        .name = "start",
        .help = "Run n full scans: start <n>",
        .tokenizeArgs = true,
        .context = NULL,
        .binding = cmd_start
    });
    embeddedCliAddBinding(cli, (CliCommandBinding){
        .name = "cal",
        .help = "Start 3-point Helmholtz calibration: cal [field_uT]",
        .tokenizeArgs = true,
        .context = NULL,
        .binding = cmd_cal
    });
    embeddedCliAddBinding(cli, (CliCommandBinding){
        .name = "cal_go",
        .help = "Advance calibration to next step",
        .tokenizeArgs = false,
        .context = NULL,
        .binding = cmd_cal_go
    });
    embeddedCliAddBinding(cli, (CliCommandBinding){
        .name = "zero",
        .help = "Capture ambient baseline: zero [reps]",
        .tokenizeArgs = true,
        .context = NULL,
        .binding = cmd_zero
    });
    embeddedCliAddBinding(cli, (CliCommandBinding){
        .name = "correct",
        .help = "Toggle live correction: correct on|off",
        .tokenizeArgs = true,
        .context = NULL,
        .binding = cmd_correct
    });
    embeddedCliAddBinding(cli, (CliCommandBinding){
        .name = "regcheck",
        .help = "Verify sensor registers: regcheck [all]",
        .tokenizeArgs = true,
        .context = NULL,
        .binding = cmd_regcheck
    });
}

void CLI_Process(void)
{
    if (cli != NULL)
    {
        embeddedCliProcess(cli);
    }
}

void CLI_ReceiveChar(char c)
{
    if (cli != NULL)
    {
        embeddedCliReceiveChar(cli, c);
    }
}
