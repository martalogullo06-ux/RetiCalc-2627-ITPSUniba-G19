#include "socket_udp.h"

static int resolve_server(const char *hostname, uint16_t port,
                          struct sockaddr_in *server)
{
    struct hostent *host = gethostbyname(hostname);
    if (!host || host->h_addrtype != AF_INET ||
        host->h_length != (int)sizeof server->sin_addr ||
        !host->h_addr_list || !host->h_addr_list[0])
        return 0;

    server->sin_family = AF_INET;
    server->sin_port = htons(port);
    memcpy(&server->sin_addr, host->h_addr_list[0], sizeof server->sin_addr);
    return 1;
}

static int set_receive_timeout(socket_udp sock)
{
#ifdef _WIN32
    DWORD timeout = 5000;
#else
    struct timeval timeout = { .tv_sec = 5, .tv_usec = 0 };
#endif
    return setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout,
                      (socket_length)sizeof timeout) == 0;
}

/* Accetta solo i datagrammi dall'indirizzo e dalla porta del server scelto. */
static int receive_reply(socket_udp sock, const struct sockaddr_in *server,
                         char reply[MESSAGE_CAPACITY])
{
    for (;;) {
        struct sockaddr_in sender = {0};
        int size = receive_datagram(sock, reply, &sender);
        if (size == -1)
            return -1;
        if (sender.sin_addr.s_addr == server->sin_addr.s_addr &&
            sender.sin_port == server->sin_port)
            return size;
    }
}

static int run_client(socket_udp sock, const struct sockaddr_in *server)
{
    char reply[MESSAGE_CAPACITY];
    if (!send_datagram(sock, GREETING, sizeof GREETING - 1, server) ||
        receive_reply(sock, server, reply) != 2 || memcmp(reply, "OK", 2) != 0) {
        fputs("Il server non ha risposto con OK. Controlla host e porta.\n", stderr);
        return EXIT_FAILURE;
    }
    puts("OK");

    char line[MESSAGE_CAPACITY];
    for (;;) {
        int status = read_input("Testo (Invio a vuoto per uscire): ",
                                line, sizeof line);
        if (status == 0 || (status == 1 && line[0] == '\0'))
            return EXIT_SUCCESS;
        if (status < 0 || !is_alphanumeric_message(line, strlen(line))) {
            fputs("Inserisci solo lettere ASCII e cifre, al massimo 1024 caratteri.\n",
                  stderr);
            continue;
        }

        size_t length = strlen(line);
        if (!send_datagram(sock, line, length, server)) {
            fputs("Invio del datagramma non riuscito.\n", stderr);
            return EXIT_FAILURE;
        }

        int received = receive_reply(sock, server, reply);
        if (received != (int)length || !is_alphanumeric_message(reply, length)) {
            fputs("Risposta del server assente o non valida.\n", stderr);
            return EXIT_FAILURE;
        }

        for (size_t i = 0; i < length; ++i) {
            if (strchr("AEIOU", reply[i]))
                putchar((unsigned char)reply[i]);
        }
        putchar('\n');
    }
}

int main(void)
{
    char hostname[256];
    char port_text[32];
    uint16_t port;
    if (read_input("Nome host del server: ", hostname, sizeof hostname) != 1 ||
        hostname[0] == '\0') {
        fputs("Nome host non valido.\n", stderr);
        return EXIT_FAILURE;
    }
    if (read_input("Porta del server: ", port_text, sizeof port_text) != 1 ||
        !parse_port(port_text, &port)) {
        fputs("Porta non valida.\n", stderr);
        return EXIT_FAILURE;
    }

    if (!initialize_sockets()) {
        fputs("Impossibile inizializzare i socket.\n", stderr);
        return EXIT_FAILURE;
    }
    int result = EXIT_FAILURE;
    struct sockaddr_in server = {0};
    if (!resolve_server(hostname, port, &server)) {
        fprintf(stderr, "Impossibile risolvere il nome host %s.\n", hostname);
    } else {
        socket_udp sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (sock == SOCKET_INVALID) {
            fputs("Impossibile creare il socket UDP.\n", stderr);
        } else {
            if (set_receive_timeout(sock))
                result = run_client(sock, &server);
            else
                fputs("Impossibile impostare il timeout di ricezione.\n", stderr);
            CLOSE_SOCKET(sock);
        }
    }

    cleanup_sockets();
    return result;
}
