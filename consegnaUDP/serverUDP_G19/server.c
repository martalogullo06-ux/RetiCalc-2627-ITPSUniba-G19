#include "socket_udp.h"

static void print_greeting(const char *message, const struct sockaddr_in *sender)
{
    struct hostent *host = gethostbyaddr((const char *)&sender->sin_addr,
                                       sizeof sender->sin_addr, AF_INET);
    char address[INET_ADDRSTRLEN];
    const char *name = host ? host->h_name
        : inet_ntop(AF_INET, &sender->sin_addr, address, sizeof address);

    printf("%s: %s", name ? name : "sconosciuto", message);
    fflush(stdout);
}

static void serve_datagrams(socket_udp sock)
{
    for (;;) {
        struct sockaddr_in sender = {0};
        char message[MESSAGE_CAPACITY];
        int received = receive_datagram(sock, message, &sender);
        if (received == -2)
            continue;
        if (received < 0) {
            if (socket_call_interrupted())
                continue;
            fputs("Errore durante la ricezione del datagramma.\n", stderr);
            return;
        }

        const char *reply = message;
        size_t reply_length = (size_t)received;
        if (reply_length == sizeof GREETING - 1 &&
            memcmp(message, GREETING, reply_length) == 0) {
            print_greeting(message, &sender);
            reply = "OK";
            reply_length = sizeof "OK" - 1;
        } else {
            if (!is_alphanumeric_message(message, reply_length))
                continue;
            for (size_t i = 0; i < reply_length; ++i) {
                if (strchr("aeiou", message[i]))
                    message[i] = (char)toupper((unsigned char)message[i]);
            }
        }

        if (!send_datagram(sock, reply, reply_length, &sender))
            fputs("Impossibile inviare la risposta al client.\n", stderr);
    }
}

int main(int argc, char *argv[])
{
    uint16_t port = 5051;
    if (argc > 2 || (argc == 2 && !parse_port(argv[1], &port))) {
        fprintf(stderr, "Uso: %s [porta da 1 a 65535]\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (!initialize_sockets()) {
        fputs("Impossibile inizializzare i socket.\n", stderr);
        return EXIT_FAILURE;
    }

    socket_udp sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == SOCKET_INVALID) {
        fputs("Impossibile creare il socket UDP.\n", stderr);
        cleanup_sockets();
        return EXIT_FAILURE;
    }

    struct sockaddr_in local = {0};
    local.sin_family = AF_INET;
    local.sin_port = htons(port);
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(sock, (struct sockaddr *)&local, sizeof local) == 0) {
        printf("In ascolto sulla porta %u\n", (unsigned)port);
        fflush(stdout);
        serve_datagrams(sock);
    } else {
        fprintf(stderr, "Impossibile usare la porta %u.\n", (unsigned)port);
    }

    CLOSE_SOCKET(sock);
    cleanup_sockets();
    return EXIT_FAILURE;
}
