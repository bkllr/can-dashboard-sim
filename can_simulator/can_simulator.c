/**
 * CAN Simulator - Virtual CAN bus data generator
 * Generates realistic vehicle data on vcan0 for dashboard testing
 */

#define _GNU_SOURCE

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <getopt.h>
#include <time.h>
#include <math.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <sys/select.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <linux/if.h>

/* ============================================================
 * Constants
 * ============================================================ */

#define ENGINE_FRAME_ID     0x100
#define BODY_FRAME_ID       0x200
#define OBD_REQUEST_ID      0x7DF
#define OBD_RESPONSE_ID     0x7E8

#define ENGINE_PERIOD_US    10000   /* 10ms */
#define BODY_PERIOD_US      50000   /* 50ms */
#define BLINKER_PERIOD_MS   500     /* 500ms toggle */

/* Scenario identifiers */
typedef enum {
    SCENARIO_DEFAULT = 0,
    SCENARIO_CITY,
    SCENARIO_HIGHWAY,
    SCENARIO_PARKING
} scenario_t;

/* Driving phase for default scenario */
typedef enum {
    PHASE_STARTUP = 0,
    PHASE_ACCEL,
    PHASE_CRUISE,
    PHASE_HIGHSPEED,
    PHASE_FAULT,
    PHASE_DECEL,
    PHASE_PARK
} phase_t;

/* ============================================================
 * Global state
 * ============================================================ */

static volatile int g_running = 1;

/* Vehicle state */
static double g_speed = 0.0;        /* km/h */
static double g_rpm = 800.0;        /* RPM */
static double g_coolant = 60.0;     /* °C */
static double g_fuel = 75.0;        /* % */

/* Body signals */
static int g_left_turn = 0;
static int g_right_turn = 0;
static int g_high_beam = 0;
static int g_low_beam = 1;          /* Always ON */
static int g_abs_fault = 0;
static int g_seatbelt_warn = 0;
static int g_parking_brake = 1;     /* Start with brake ON */
static int g_door_open = 0;

/* ============================================================
 * Utility functions
 * ============================================================ */

static void signal_handler(int sig) {
    (void)sig;
    g_running = 0;
}

static double get_time_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1.0e9;
}

static double lerp(double a, double b, double t) {
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    return a + (b - a) * t;
}

/* ============================================================
 * CAN frame encoding
 * ============================================================ */

static void encode_engine_frame(struct can_frame *frame) {
    memset(frame, 0, sizeof(*frame));
    frame->can_id = ENGINE_FRAME_ID;
    frame->can_dlc = 8;

    /* VehicleSpeed: bit 0-15, factor=0.05625, offset=0 */
    uint16_t speed_raw = (uint16_t)(g_speed / 0.05625);
    frame->data[0] = (uint8_t)(speed_raw & 0xFF);
    frame->data[1] = (uint8_t)((speed_raw >> 8) & 0xFF);

    /* EngineRPM: bit 16-31, factor=0.25, offset=0 */
    uint16_t rpm_raw = (uint16_t)(g_rpm / 0.25);
    frame->data[2] = (uint8_t)(rpm_raw & 0xFF);
    frame->data[3] = (uint8_t)((rpm_raw >> 8) & 0xFF);

    /* CoolantTemp: bit 32-39, factor=1, offset=-40 */
    uint8_t coolant_raw = (uint8_t)(g_coolant + 40.0);
    frame->data[4] = coolant_raw;

    /* FuelLevel: bit 40-47, factor=0.5, offset=0 */
    uint8_t fuel_raw = (uint8_t)(g_fuel / 0.5);
    frame->data[5] = fuel_raw;

    frame->data[6] = 0;
    frame->data[7] = 0;
}

static void encode_body_frame(struct can_frame *frame) {
    memset(frame, 0, sizeof(*frame));
    frame->can_id = BODY_FRAME_ID;
    frame->can_dlc = 8;

    uint8_t byte0 = 0;
    byte0 |= (g_left_turn & 1) << 0;
    byte0 |= (g_right_turn & 1) << 1;
    byte0 |= (g_high_beam & 1) << 2;
    byte0 |= (g_low_beam & 1) << 3;
    byte0 |= (g_abs_fault & 1) << 4;
    byte0 |= (g_seatbelt_warn & 1) << 5;
    byte0 |= (g_parking_brake & 1) << 6;
    byte0 |= (g_door_open & 1) << 7;

    frame->data[0] = byte0;
}

/* ============================================================
 * Default scenario (60s cycle)
 * ============================================================ */

static void update_default_scenario(double cycle_time) {
    /* Phase timings: startup=2, accel=10, cruise=20, highspeed=10, fault=5, decel=10, park=3 = 60s */
    double t;
    phase_t phase;

    if (cycle_time < 2.0) {
        phase = PHASE_STARTUP;
        t = cycle_time / 2.0;
    } else if (cycle_time < 12.0) {
        phase = PHASE_ACCEL;
        t = (cycle_time - 2.0) / 10.0;
    } else if (cycle_time < 32.0) {
        phase = PHASE_CRUISE;
        t = (cycle_time - 12.0) / 20.0;
    } else if (cycle_time < 42.0) {
        phase = PHASE_HIGHSPEED;
        t = (cycle_time - 32.0) / 10.0;
    } else if (cycle_time < 47.0) {
        phase = PHASE_FAULT;
        t = (cycle_time - 42.0) / 5.0;
    } else if (cycle_time < 57.0) {
        phase = PHASE_DECEL;
        t = (cycle_time - 47.0) / 10.0;
    } else {
        phase = PHASE_PARK;
        t = (cycle_time - 57.0) / 3.0;
    }

    /* Blinker state based on 500ms period */
    int blinker_on = ((int)(cycle_time * 1000.0) / BLINKER_PERIOD_MS) % 2 == 0;

    /* Reset signals */
    g_left_turn = 0;
    g_right_turn = 0;
    g_high_beam = 0;
    g_abs_fault = 0;
    g_seatbelt_warn = 0;
    g_door_open = 0;

    switch (phase) {
    case PHASE_STARTUP:
        g_speed = 0.0;
        g_rpm = 800.0;
        g_parking_brake = (t < 0.7) ? 1 : 0;
        g_seatbelt_warn = (t < 0.5) ? 1 : 0;
        break;

    case PHASE_ACCEL:
        g_speed = lerp(0.0, 60.0, t);
        g_rpm = lerp(800.0, 2500.0, t);
        g_parking_brake = 0;
        /* Left turn signal flashing for first 3s of accel phase */
        if ((cycle_time - 2.0) < 3.0) {
            g_left_turn = blinker_on;
        }
        break;

    case PHASE_CRUISE:
        g_speed = 60.0;
        g_rpm = 2000.0;
        g_parking_brake = 0;
        break;

    case PHASE_HIGHSPEED:
        g_speed = lerp(60.0, 120.0, t);
        g_rpm = lerp(2000.0, 3500.0, t);
        g_high_beam = 1;
        g_parking_brake = 0;
        break;

    case PHASE_FAULT:
        g_speed = 120.0;
        g_rpm = 3500.0;
        g_abs_fault = 1;
        g_high_beam = 1;
        g_parking_brake = 0;
        break;

    case PHASE_DECEL:
        g_speed = lerp(120.0, 0.0, t);
        g_rpm = lerp(3500.0, 800.0, t);
        g_right_turn = blinker_on;
        g_parking_brake = 0;
        break;

    case PHASE_PARK:
        g_speed = 0.0;
        g_rpm = 800.0;
        g_parking_brake = 1;
        break;
    }

    /* Coolant: 60 → 90 over the cycle */
    g_coolant = lerp(60.0, 90.0, cycle_time / 60.0);

    /* Fuel: slowly decrease from 75% */
    g_fuel = 75.0 - (cycle_time / 60.0) * 0.5;
    if (g_fuel < 0.0) g_fuel = 0.0;

    /* Low beam always on */
    g_low_beam = 1;
}

/* ============================================================
 * City scenario (30s cycle)
 * ============================================================ */

static void update_city_scenario(double cycle_time) {
    int blinker_on = ((int)(cycle_time * 1000.0) / BLINKER_PERIOD_MS) % 2 == 0;

    g_left_turn = 0;
    g_right_turn = 0;
    g_high_beam = 0;
    g_abs_fault = 0;
    g_seatbelt_warn = 0;
    g_door_open = 0;
    g_parking_brake = 0;
    g_low_beam = 1;

    double t;

    if (cycle_time < 3.0) {
        /* Stop 3s */
        g_speed = 0.0;
        g_rpm = 800.0;
        g_parking_brake = 1;
    } else if (cycle_time < 8.0) {
        /* Accel 5s: 0→40 */
        t = (cycle_time - 3.0) / 5.0;
        g_speed = lerp(0.0, 40.0, t);
        g_rpm = lerp(800.0, 2000.0, t);
        g_left_turn = blinker_on;
    } else if (cycle_time < 13.0) {
        /* Cruise 5s: 40 */
        g_speed = 40.0;
        g_rpm = 1500.0;
    } else if (cycle_time < 16.0) {
        /* Decel 3s: 40→0 */
        t = (cycle_time - 13.0) / 3.0;
        g_speed = lerp(40.0, 0.0, t);
        g_rpm = lerp(1500.0, 800.0, t);
        g_right_turn = blinker_on;
    } else if (cycle_time < 18.0) {
        /* Stop 2s */
        g_speed = 0.0;
        g_rpm = 800.0;
        g_parking_brake = 1;
    } else if (cycle_time < 22.0) {
        /* Accel 4s: 0→30 */
        t = (cycle_time - 18.0) / 4.0;
        g_speed = lerp(0.0, 30.0, t);
        g_rpm = lerp(800.0, 1800.0, t);
        g_right_turn = blinker_on;
    } else if (cycle_time < 25.0) {
        /* Decel 3s: 30→0 */
        t = (cycle_time - 22.0) / 3.0;
        g_speed = lerp(30.0, 0.0, t);
        g_rpm = lerp(1800.0, 800.0, t);
        g_left_turn = blinker_on;
    } else {
        /* Stop 5s */
        g_speed = 0.0;
        g_rpm = 800.0;
        g_parking_brake = 1;
    }

    g_coolant = lerp(70.0, 85.0, cycle_time / 30.0);
    g_fuel = 75.0 - (cycle_time / 30.0) * 0.3;
    if (g_fuel < 0.0) g_fuel = 0.0;
}

/* ============================================================
 * Highway scenario (40s cycle)
 * ============================================================ */

static void update_highway_scenario(double cycle_time) {
    g_left_turn = 0;
    g_right_turn = 0;
    g_high_beam = 1;   /* Always ON on highway */
    g_abs_fault = 0;
    g_seatbelt_warn = 0;
    g_door_open = 0;
    g_parking_brake = 0;
    g_low_beam = 1;

    double t;

    if (cycle_time < 10.0) {
        /* Accel 10s: 0→120 */
        t = cycle_time / 10.0;
        g_speed = lerp(0.0, 120.0, t);
        g_rpm = lerp(800.0, 3500.0, t);
    } else if (cycle_time < 30.0) {
        /* Cruise 20s: 120 */
        g_speed = 120.0;
        g_rpm = 3000.0;
    } else if (cycle_time < 35.0) {
        /* ABS fault 5s */
        g_speed = 120.0;
        g_rpm = 3000.0;
        g_abs_fault = 1;
    } else {
        /* Decel 5s: 120→80 */
        t = (cycle_time - 35.0) / 5.0;
        g_speed = lerp(120.0, 80.0, t);
        g_rpm = lerp(3000.0, 2200.0, t);
    }

    g_coolant = lerp(75.0, 95.0, cycle_time / 40.0);
    g_fuel = 75.0 - (cycle_time / 40.0) * 0.8;
    if (g_fuel < 0.0) g_fuel = 0.0;
}

/* ============================================================
 * Parking scenario (20s cycle)
 * ============================================================ */

static void update_parking_scenario(double cycle_time) {
    int blinker_on = ((int)(cycle_time * 1000.0) / BLINKER_PERIOD_MS) % 2 == 0;
    (void)blinker_on;

    g_left_turn = 0;
    g_right_turn = 0;
    g_high_beam = 0;
    g_abs_fault = 0;
    g_seatbelt_warn = 0;
    g_door_open = 0;
    g_parking_brake = 0;
    g_low_beam = 1;

    double t;

    if (cycle_time < 5.0) {
        /* Low speed 5s: 0→10 */
        t = cycle_time / 5.0;
        g_speed = lerp(0.0, 10.0, t);
        g_rpm = lerp(800.0, 1000.0, t);
    } else if (cycle_time < 8.0) {
        /* Stop 3s */
        g_speed = 0.0;
        g_rpm = 800.0;
        g_parking_brake = 1;
    } else if (cycle_time < 13.0) {
        /* Reverse 5s (simulated as low speed) */
        t = (cycle_time - 8.0) / 5.0;
        g_speed = lerp(0.0, 5.0, t);
        g_rpm = 900.0;
        g_right_turn = 1;
        g_left_turn = 1;  /* Both blinkers for reverse */
    } else if (cycle_time < 16.0) {
        /* Stop 3s */
        g_speed = 0.0;
        g_rpm = 800.0;
        g_parking_brake = 1;
    } else if (cycle_time < 18.0) {
        /* Door open 2s */
        g_speed = 0.0;
        g_rpm = 800.0;
        g_parking_brake = 1;
        g_door_open = 1;
    } else {
        /* Door close 2s */
        g_speed = 0.0;
        g_rpm = 800.0;
        g_parking_brake = 1;
        g_door_open = 0;
    }

    g_coolant = lerp(60.0, 70.0, cycle_time / 20.0);
    g_fuel = 75.0 - (cycle_time / 20.0) * 0.1;
    if (g_fuel < 0.0) g_fuel = 0.0;
}

/* ============================================================
 * Scenario dispatcher
 * ============================================================ */

static double get_cycle_duration(scenario_t scenario) {
    switch (scenario) {
    case SCENARIO_CITY:    return 30.0;
    case SCENARIO_HIGHWAY: return 40.0;
    case SCENARIO_PARKING: return 20.0;
    default:               return 60.0;
    }
}

static void update_scenario(scenario_t scenario, double elapsed) {
    double cycle = get_cycle_duration(scenario);
    double cycle_time = fmod(elapsed, cycle);

    switch (scenario) {
    case SCENARIO_CITY:
        update_city_scenario(cycle_time);
        break;
    case SCENARIO_HIGHWAY:
        update_highway_scenario(cycle_time);
        break;
    case SCENARIO_PARKING:
        update_parking_scenario(cycle_time);
        break;
    default:
        update_default_scenario(cycle_time);
        break;
    }
}

/* ============================================================
 * OBD-II diagnostic handler
 * ============================================================ */

static void handle_obd_request(int sock, const struct can_frame *req) {
    /* Check if this is a Mode 03 (Read DTC) request */
    if (req->can_dlc < 2) return;

    /* Standard OBD-II: first byte is length, second is mode */
    uint8_t mode = req->data[1];

    if (mode == 0x03) {
        /* Respond with 1 DTC: P0100 */
        struct can_frame resp;
        memset(&resp, 0, sizeof(resp));
        resp.can_id = OBD_RESPONSE_ID;
        resp.can_dlc = 8;
        resp.data[0] = 0x43;  /* Response to mode 03 */
        resp.data[1] = 0x01;  /* Number of DTCs */
        resp.data[2] = 0x01;  /* DTC high byte (P0100) */
        resp.data[3] = 0x00;  /* DTC low byte */
        resp.data[4] = 0x00;
        resp.data[5] = 0x00;
        resp.data[6] = 0x00;
        resp.data[7] = 0x00;

        if (write(sock, &resp, sizeof(resp)) < 0) {
            perror("OBD response write failed");
        } else {
            printf("[OBD-II] Responded to Mode 03 request with DTC P0100\n");
        }
    }
}

static void check_obd_requests(int sock) {
    fd_set readfds;
    struct timeval tv;
    struct can_frame frame;

    FD_ZERO(&readfds);
    FD_SET(sock, &readfds);
    tv.tv_sec = 0;
    tv.tv_usec = 0;  /* Non-blocking check */

    int ret = select(sock + 1, &readfds, NULL, NULL, &tv);
    if (ret > 0 && FD_ISSET(sock, &readfds)) {
        ssize_t nbytes = read(sock, &frame, sizeof(frame));
        if (nbytes > 0 && frame.can_id == OBD_REQUEST_ID) {
            handle_obd_request(sock, &frame);
        }
    }
}

/* ============================================================
 * ASC replay
 * ============================================================ */

static int run_asc_replay(int sock, const char *filepath) {
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        fprintf(stderr, "Error: Cannot open ASC file: %s\n", filepath);
        return -1;
    }

    printf("[Replay] Playing ASC file: %s\n", filepath);

    char line[512];
    double prev_timestamp = -1.0;

    while (g_running && fgets(line, sizeof(line), fp)) {
        /* Skip comments and headers */
        if (line[0] == '\0' || line[0] == '\n' || line[0] == ';' ||
            strncmp(line, "date", 4) == 0 || strncmp(line, "base", 4) == 0 ||
            strncmp(line, "Start", 5) == 0) {
            continue;
        }

        /* Parse: <timestamp> 1 <id>h Rx d <dlc> <data bytes...> */
        double timestamp;
        char channel[16], id_str[16], dir[8], type[8];
        int dlc;
        unsigned int data_bytes[8] = {0};

        int parsed = sscanf(line, "%lf %15s %15s %7s %7s %d %x %x %x %x %x %x %x %x",
                           &timestamp, channel, id_str, dir, type, &dlc,
                           &data_bytes[0], &data_bytes[1], &data_bytes[2], &data_bytes[3],
                           &data_bytes[4], &data_bytes[5], &data_bytes[6], &data_bytes[7]);

        if (parsed < 6) continue;

        /* Extract CAN ID (remove trailing 'h' if present) */
        unsigned int can_id = 0;
        size_t id_len = strlen(id_str);
        if (id_len > 0 && (id_str[id_len - 1] == 'h' || id_str[id_len - 1] == 'H')) {
            id_str[id_len - 1] = '\0';
        }
        sscanf(id_str, "%x", &can_id);

        /* Delay based on timestamp difference */
        if (prev_timestamp >= 0.0) {
            double delay = timestamp - prev_timestamp;
            if (delay > 0.0 && delay < 10.0) {
                usleep((useconds_t)(delay * 1000000.0));
            }
        }
        prev_timestamp = timestamp;

        /* Build and send CAN frame */
        struct can_frame frame;
        memset(&frame, 0, sizeof(frame));
        frame.can_id = can_id;
        frame.can_dlc = (dlc > 8) ? 8 : (uint8_t)dlc;

        for (int i = 0; i < frame.can_dlc && i < 8; i++) {
            frame.data[i] = (uint8_t)data_bytes[i];
        }

        if (write(sock, &frame, sizeof(frame)) < 0) {
            if (errno == ENOBUFS) {
                usleep(1000);
                write(sock, &frame, sizeof(frame));
            } else {
                perror("Replay write failed");
            }
        }
    }

    fclose(fp);
    printf("[Replay] Finished.\n");
    return 0;
}

/* ============================================================
 * Socket setup
 * ============================================================ */

static int create_can_socket(const char *ifname) {
    int sock = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (sock < 0) {
        perror("socket(PF_CAN) failed");
        return -1;
    }

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ - 1);

    if (ioctl(sock, SIOCGIFINDEX, &ifr) < 0) {
        perror("ioctl(SIOCGIFINDEX) failed");
        fprintf(stderr, "Hint: Is '%s' interface up? Try: sudo ip link add dev %s type vcan && sudo ip link set up %s\n",
                ifname, ifname, ifname);
        close(sock);
        return -1;
    }

    struct sockaddr_can addr;
    memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind failed");
        close(sock);
        return -1;
    }

    /* Set non-blocking for OBD-II read */
    int flags = fcntl(sock, F_GETFL, 0);
    if (flags >= 0) {
        fcntl(sock, F_SETFL, flags | O_NONBLOCK);
    }

    return sock;
}

/* ============================================================
 * Usage / help
 * ============================================================ */

static void print_usage(const char *prog) {
    printf("Usage: %s [OPTIONS]\n", prog);
    printf("\nOptions:\n");
    printf("  -i, --interface <name>   CAN interface (default: vcan0)\n");
    printf("  -s, --scenario <name>    Scenario: default, city, highway, parking\n");
    printf("  -r, --replay <file>      Replay ASC format file\n");
    printf("  -h, --help               Show this help message\n");
    printf("\nScenarios:\n");
    printf("  default  - Full driving cycle (60s): startup→accel→cruise→highspeed→fault→decel→park\n");
    printf("  city     - City driving (30s): frequent stops and turns\n");
    printf("  highway  - Highway driving (40s): high speed cruise with ABS fault\n");
    printf("  parking  - Parking (20s): low speed, reverse, door operations\n");
}

/* ============================================================
 * Main loop
 * ============================================================ */

int main(int argc, char *argv[]) {
    const char *interface = "vcan0";
    const char *replay_file = NULL;
    scenario_t scenario = SCENARIO_DEFAULT;

    /* Parse command line arguments */
    static struct option long_options[] = {
        {"interface", required_argument, NULL, 'i'},
        {"scenario",  required_argument, NULL, 's'},
        {"replay",    required_argument, NULL, 'r'},
        {"help",      no_argument,       NULL, 'h'},
        {NULL, 0, NULL, 0}
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "i:s:r:h", long_options, NULL)) != -1) {
        switch (opt) {
        case 'i':
            interface = optarg;
            break;
        case 's':
            if (strcmp(optarg, "city") == 0)
                scenario = SCENARIO_CITY;
            else if (strcmp(optarg, "highway") == 0)
                scenario = SCENARIO_HIGHWAY;
            else if (strcmp(optarg, "parking") == 0)
                scenario = SCENARIO_PARKING;
            else if (strcmp(optarg, "default") == 0)
                scenario = SCENARIO_DEFAULT;
            else {
                fprintf(stderr, "Unknown scenario: %s\n", optarg);
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }
            break;
        case 'r':
            replay_file = optarg;
            break;
        case 'h':
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        default:
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    /* Install signal handler */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = signal_handler;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    /* Create CAN socket */
    int sock = create_can_socket(interface);
    if (sock < 0) {
        return EXIT_FAILURE;
    }

    /* Print startup info */
    const char *scenario_names[] = {"default", "city", "highway", "parking"};
    printf("===========================================\n");
    printf("  CAN Simulator Started\n");
    printf("  Interface: %s\n", interface);
    if (replay_file) {
        printf("  Mode: ASC Replay\n");
        printf("  File: %s\n", replay_file);
    } else {
        printf("  Scenario: %s (%.0fs cycle)\n",
               scenario_names[scenario], get_cycle_duration(scenario));
    }
    printf("  Engine frame (0x100): every 10ms\n");
    printf("  Body frame (0x200): every 50ms\n");
    printf("  Press Ctrl+C to stop\n");
    printf("===========================================\n");

    /* ASC replay mode */
    if (replay_file) {
        int ret = run_asc_replay(sock, replay_file);
        close(sock);
        return (ret == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    /* Normal simulation loop */
    double start_time = get_time_sec();
    double last_engine_send = 0.0;
    double last_body_send = 0.0;

    struct can_frame engine_frame, body_frame;

    while (g_running) {
        double now = get_time_sec();
        double elapsed = now - start_time;

        /* Update vehicle state based on scenario */
        update_scenario(scenario, elapsed);

        /* Send engine frame every 10ms */
        if ((now - last_engine_send) >= 0.010) {
            encode_engine_frame(&engine_frame);
            ssize_t nbytes = write(sock, &engine_frame, sizeof(engine_frame));
            if (nbytes < 0 && errno != ENOBUFS) {
                if (errno == ENETDOWN || errno == EBADF) {
                    fprintf(stderr, "CAN interface down, exiting.\n");
                    break;
                }
            }
            last_engine_send = now;
        }

        /* Send body frame every 50ms */
        if ((now - last_body_send) >= 0.050) {
            encode_body_frame(&body_frame);
            ssize_t nbytes = write(sock, &body_frame, sizeof(body_frame));
            if (nbytes < 0 && errno != ENOBUFS) {
                if (errno == ENETDOWN || errno == EBADF) {
                    fprintf(stderr, "CAN interface down, exiting.\n");
                    break;
                }
            }
            last_body_send = now;
        }

        /* Check for OBD-II requests (non-blocking) */
        check_obd_requests(sock);

        /* Sleep for ~1ms to avoid busy-waiting */
        usleep(1000);
    }

    printf("\nCAN Simulator stopped.\n");
    close(sock);
    return EXIT_SUCCESS;
}
