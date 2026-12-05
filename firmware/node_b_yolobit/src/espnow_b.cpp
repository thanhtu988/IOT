// espnow_b.cpp - ESP-NOW phia Node B: nhan lenh, tra ACK, gui trang thai moi 5 s. T06
#include "node_b.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

struct Rx { uint8_t mac[6]; si_packet_t p; };

static QueueHandle_t q_rx;
static TaskHandle_t h_task;
static uint8_t a_mac[6] = NODE_A_MAC;
static bool a_known = false;
static uint16_t my_seq = 0;
static si_dedup_t dedup = {0, false};

static void add_peer(const uint8_t *mac) {
    if (esp_now_is_peer_exist(mac)) return;
    esp_now_peer_info_t pi = {};
    memcpy(pi.peer_addr, mac, 6);
    pi.channel = 0;   // kenh hien tai
    pi.ifidx = WIFI_IF_STA;
    esp_now_add_peer(&pi);
}

#if ESP_ARDUINO_VERSION_MAJOR >= 3
static void on_recv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
    const uint8_t *mac = info->src_addr;
#else
static void on_recv(const uint8_t *mac, const uint8_t *data, int len) {
#endif
    if (!si_valid(data, len)) return;
    Rx r;
    memcpy(r.mac, mac, 6);
    memcpy(&r.p, data, sizeof(si_packet_t));
    if (r.p.node_id != NODE_A) return;
    xQueueSend(q_rx, &r, 0);
}

static void fill(si_packet_t &p) {
    p.pump_state = relay_pump();
    p.fan_state = relay_fan_state();
    p.tank_ok = relay_tank_ok();
    p.dist_mm = relay_dist();
}

static void send_status() {
    if (!a_known) return;
    si_packet_t p;
    si_init(&p, PK_DATA, NODE_B, ++my_seq);
    fill(p);
    esp_now_send(a_mac, (uint8_t *)&p, sizeof(p));
}

static void handle(Rx &r) {
    si_packet_t &in = r.p;
    if (!a_known || memcmp(a_mac, r.mac, 6) != 0) {
        memcpy(a_mac, r.mac, 6);
        a_known = true;
        add_peer(a_mac);
        Serial.printf("[ESPNOW] Node A = %02X:%02X:%02X:%02X:%02X:%02X\n", a_mac[0], a_mac[1], a_mac[2], a_mac[3], a_mac[4], a_mac[5]);
    }
    // DATA va CMD cua Node A deu mang so muc nuoc moi nhat
    relay_set_level(in.tank_ok, in.dist_mm);
    relay_set_fault(in.fault);
    if (in.type != PK_CMD) return;

    uint8_t res = RS_OK;
    if (si_is_dup(&dedup, in.seq)) {
        Serial.printf("[ESPNOW] Lenh trung seq=%u -> chi ACK\n", in.seq);
    } else {
        switch (in.cmd) {
            case C_WATER:   res = relay_water(in.arg, S_ESPNOW); break;
            case C_STOP:    relay_stop(S_ESPNOW); break;
            case C_FAN_ON:  relay_fan(true, S_ESPNOW); break;
            case C_FAN_OFF: relay_fan(false, S_ESPNOW); break;
            default: break;
        }
    }
    si_packet_t ack;
    si_init(&ack, PK_ACK, NODE_B, in.seq);
    ack.cmd = in.cmd;
    fill(ack);
    ack.reserved[0] = res;
    esp_now_send(r.mac, (uint8_t *)&ack, sizeof(ack));
}

void espnow_notify() {
    if (h_task) xTaskNotifyGive(h_task);
}

void espnow_begin() {
    q_rx = xQueueCreate(16, sizeof(Rx));
    if (esp_now_init() != ESP_OK) { Serial.println("[ESPNOW] Khoi tao THAT BAI"); return; }
    esp_now_register_recv_cb(on_recv);
    static const uint8_t zero[6] = {0};
    if (memcmp(a_mac, zero, 6) != 0) { add_peer(a_mac); a_known = true; }
    uint8_t ch; wifi_second_chan_t sc;
    esp_wifi_get_channel(&ch, &sc);
    Serial.printf("[ESPNOW] MAC Node B = %s, kenh %u\n", WiFi.macAddress().c_str(), ch);
}

void task_espnow(void *) {
    h_task = xTaskGetCurrentTaskHandle();
    uint32_t next = millis() + STATUS_MS;
    for (;;) {
        Rx r;
        int32_t wait = (int32_t)(next - millis());
        if (wait < 0) wait = 0;
        if (xQueueReceive(q_rx, &r, pdMS_TO_TICKS(wait < 20 ? wait : 20)) == pdTRUE) handle(r);
        // trang thai doi (lenh, IR, tu tat) -> gui ngay; khong thi moi 5 s
        if (ulTaskNotifyTake(pdTRUE, 0) || (int32_t)(millis() - next) >= 0) {
            send_status();
            next = millis() + STATUS_MS;
        }
    }
}
