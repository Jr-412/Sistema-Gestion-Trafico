#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <zmq.h>
#include "../config.h"

/**
 * Sensor de Espira Inductiva (PC1).
 * Publica EVENT_CONTEO_VEHICULAR cada N segundos vía ZMQ PUB.
 * Se conecta al Broker XSUB en el puerto configurado.
 *
 * Payload JSON:
 * {
 *   "tipo": "EVENT_CONTEO_VEHICULAR",
 *   "sensor_id": "ESP_INT_C5",
 *   "interseccion": "INT_C5",
 *   "vehiculos_contados": 12,
 *   "timestamp": 1712170830
 * }
 *
 * Uso: sensor_espira [interseccion] [broker_host]
 */

static void generar_evento_json(char *buffer, size_t size, const char *sensor_id, const char *interseccion) {
    int vehiculos = rand() % 11; /* 0-10 vehículos (menos congestión) */
    long timestamp = (long)time(NULL);

    snprintf(buffer, size,
        "{"
        "\"tipo\":\"EVENT_CONTEO_VEHICULAR\","
        "\"sensor_id\":\"%s\","
        "\"interseccion\":\"%s\","
        "\"vehiculos_contados\":%d,"
        "\"timestamp_inicio\":%ld,"
        "\"timestamp_fin\":%ld,"
        "\"timestamp\":%ld"
        "}",
        sensor_id, interseccion,
        vehiculos,
        timestamp - 30, timestamp,
        timestamp);
}

int main(int argc, char *argv[]) {
    
    const char *interseccion;
    const char *broker_host;

    if (argc >= 2) {
        interseccion = argv[1];
    } else {
        interseccion = "INT_A1";
    }

    if (argc >= 3) {
        broker_host = argv[2];
    } else {
        broker_host = "localhost";
    }

    char sensor_id[64];
    snprintf(sensor_id, sizeof(sensor_id), "ESP_%s", interseccion);

    char broker_addr[128];
    snprintf(broker_addr, sizeof(broker_addr), "tcp://%s:%d", broker_host, PORT_BROKER_XSUB);

    srand((unsigned int)time(NULL) ^ (unsigned int)obtener_pid());

    void *contexto = zmq_ctx_new();
    void *pub = zmq_socket(contexto, ZMQ_PUB);

    if (zmq_connect(pub, broker_addr) != 0) {
        fprintf(stderr, "[ESPIRA:%s] Error conectando a %s: %s\n",
                sensor_id, broker_addr, zmq_strerror(zmq_errno()));
        return 1;
    }

    printf("[ESPIRA:%s] Conectado a %s | Interseccion: %s\n",
           sensor_id, broker_addr, interseccion);

    /* Pausa breve para que el SUB se estabilice en el broker */
    dormir_ms(1000);

    char topico[] = "EVENT_CONTEO_VEHICULAR";
    char json[BUFFER_SIZE];

    while (1) {
        generar_evento_json(json, sizeof(json), sensor_id, interseccion);

        /* Enviar multipart: [TOPICO][JSON] */
        zmq_send(pub, topico, strlen(topico), ZMQ_SNDMORE);
        zmq_send(pub, json, strlen(json), 0);

        printf("[ESPIRA:%s] %s -> %s\n", sensor_id, interseccion, json);

        dormir_ms(SENSOR_ESPIRA_INTERVALO_MS);
    }

    zmq_close(pub);
    zmq_ctx_destroy(contexto);
    return 0;
}
