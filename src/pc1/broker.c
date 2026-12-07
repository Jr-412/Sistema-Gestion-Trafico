#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zmq.h>
#include "../config.h"

// Broker ZMQ (PC1).
// Proxy XSUB/XPUB que agrega los eventos de todos los sensores
// y los reenvía a los suscriptores (ServicioAnalitica en PC2).
//
// XSUB BIND en tcp://*:5555 ← sensores conectan aquí (PUB→XSUB)
// XPUB BIND en tcp://*:5556 ← Analítica se suscribe aquí (XPUB→SUB)
//
// Uso: broker [puerto_xsub] [puerto_xpub]

int main(int argc, char *argv[]) {
    int puerto_sub = PORT_BROKER_XSUB;
    int puerto_pub = PORT_BROKER_XPUB;

    if (argc >= 3) {
        puerto_sub = atoi(argv[1]);
        puerto_pub = atoi(argv[2]);
    }

    void *contexto = zmq_ctx_new();
    if (!contexto) {
        fprintf(stderr, "[BROKER] Error creando contexto ZMQ\n");
        return 1;
    }

    /* Socket que recibe publicaciones de los sensores */
    void *xsub = zmq_socket(contexto, ZMQ_XSUB);
    char addr_sub[64];
    snprintf(addr_sub, sizeof(addr_sub), "tcp://*:%d", puerto_sub);
    if (zmq_bind(xsub, addr_sub) != 0) {
        fprintf(stderr, "[BROKER] Error bind XSUB en %s: %s\n", addr_sub, zmq_strerror(zmq_errno()));
        return 1;
    }

    /* Socket que reenvía a los suscriptores */
    void *xpub = zmq_socket(contexto, ZMQ_XPUB);
    char addr_pub[64];
    snprintf(addr_pub, sizeof(addr_pub), "tcp://*:%d", puerto_pub);
    if (zmq_bind(xpub, addr_pub) != 0) {
        fprintf(stderr, "[BROKER] Error bind XPUB en %s: %s\n", addr_pub, zmq_strerror(zmq_errno()));
        return 1;
    }

    printf("[BROKER] Iniciado — XSUB:%d | XPUB:%d\n", puerto_sub, puerto_pub);
    printf("[BROKER] Listo y en ejecución — escuchando sensores y suscriptores\n");

    /* Proxy bloquea: reenvía todo de XSUB a XPUB */
    zmq_proxy(xsub, xpub, NULL);

    /* Solo se alcanza si hay error */
    zmq_close(xsub);
    zmq_close(xpub);
    zmq_ctx_destroy(contexto);

    return 0;
}
