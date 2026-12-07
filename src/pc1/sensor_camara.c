#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <zmq.h>
#include "../config.h"

/**
 * Sensor de Cámara (PC1).
 * Publica EVENT_LONGITUD_COLA cada N segundos vía ZMQ PUB.
 * Se conecta al Broker XSUB en el puerto configurado.
 *
 * Payload JSON:
 * {
 *   "tipo": "EVENT_LONGITUD_COLA",
 *   "sensor_id": "CAM_INT_B3",
 *   "interseccion": "INT_B3",
 *   "volumen": 8,
 *   "velocidad_promedio": 32.5,
 *   "timestamp": 1712170830
 * }
 *
 * Uso: sensor_camara [interseccion] [broker_host]
 */

static void generar_evento_json(char *buffer, size_t size,const char *sensor_id, const char *interseccion) {
    
    int volumen = rand() % 6;                          /* 0-5 vehículos en cola (menos congestión) */
    double velocidad = 40.0 + ((rand() % 200) / 10.0);  /* 40-60 km/h (más fluido) */
    long timestamp = (long)time(NULL);

    snprintf(buffer, size,
        "{"
        "\"tipo\":\"EVENT_LONGITUD_COLA\","
        "\"sensor_id\":\"%s\","
        "\"interseccion\":\"%s\","
        "\"volumen\":%d,"
        "\"velocidad_promedio\":%.1f,"
        "\"timestamp\":%ld"
        "}",
        sensor_id, interseccion,
        volumen, velocidad,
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
    snprintf(sensor_id, sizeof(sensor_id), "CAM_%s", interseccion);

    char broker_addr[128];
    snprintf(broker_addr, sizeof(broker_addr), "tcp://%s:%d", broker_host, PORT_BROKER_XSUB);

    srand((unsigned int)time(NULL) ^ (unsigned int)obtener_pid());

    void *contexto = zmq_ctx_new();
    void *pub = zmq_socket(contexto, ZMQ_PUB);

    if (zmq_connect(pub, broker_addr) != 0) {
        fprintf(stderr, "[CAMARA:%s] Error conectando a %s: %s\n", sensor_id, broker_addr, zmq_strerror(zmq_errno()));
        return 1;
    }

    printf("[CAMARA:%s] Conectado a %s | Interseccion: %s\n", sensor_id, broker_addr, interseccion);

    dormir_ms(1000);

    char topico[] = "EVENT_LONGITUD_COLA";
    char json[BUFFER_SIZE];

    while (1) {
        generar_evento_json(json, sizeof(json), sensor_id, interseccion);

        zmq_send(pub, topico, strlen(topico), ZMQ_SNDMORE);
        zmq_send(pub, json, strlen(json), 0);

        printf("[CAMARA:%s] %s -> %s\n", sensor_id, interseccion, json);

        dormir_ms(SENSOR_CAMARA_INTERVALO_MS);
    }

    zmq_close(pub);
    zmq_ctx_destroy(contexto);
    return 0;
}
