#ifndef SOCKET_UDP_H
#define SOCKET_UDP_H

#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET socket_udp;
typedef int socket_length;
#define SOCKET_INVALID INVALID_SOCKET
#define CLOSE_SOCKET closesocket
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
typedef int socket_udp;
typedef socklen_t socket_length;
#define SOCKET_INVALID (-1)
#define CLOSE_SOCKET close
#endif

#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MESSAGE_CAPACITY = 1025 };
#define GREETING "ciao\n"

static inline int initialize_sockets(void)
{
#ifdef _WIN32
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
#else
    return 1;
#endif
}

static inline void cleanup_sockets(void)
{
#ifdef _WIN32
    WSACleanup();
#endif
}

static inline int socket_call_interrupted(void)
{
#ifdef _WIN32
    return WSAGetLastError() == WSAEINTR;
#else
    return errno == EINTR;
#endif
}

static inline int read_input(const char *prompt, char *line, size_t capacity)
{
    fputs(prompt, stdout);
    fflush(stdout);

    int byte = getchar();
    if (byte == EOF)
        return 0;

    size_t length = 0;
    int valid = 1;
    while (byte != '\n' && byte != EOF) {
        int next = getchar();
        if (byte == '\r' && (next == '\n' || next == EOF))
            break;
        if (byte == '\0' || length == capacity - 1)
            valid = 0;
        else if (valid)
            line[length++] = (char)byte;
        byte = next;
    }

    line[length] = '\0';
    if (ferror(stdin))
        return 0;
    return valid ? 1 : -1;
}

static inline int parse_port(const char *input, uint16_t *port)
{
    char *end;
    errno = 0;
    long value = strtol(input, &end, 10);
    if (end == input || errno == ERANGE || value < 1 || value > 65535)
        return 0;
    while (isspace((unsigned char)*end))
        ++end;
    if (*end)
        return 0;
    *port = (uint16_t)value;
    return 1;
}

static inline int is_alphanumeric_message(const char *data, size_t length)
{
    if (length == 0)
        return 0;
    for (size_t i = 0; i < length; ++i) {
        char c = data[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9')))
            return 0;
    }
    return 1;
}

static inline int send_datagram(socket_udp sock, const char *data, size_t length,
                                const struct sockaddr_in *recipient)
{
    int sent;
    do {
        sent = (int)sendto(sock, data, (int)length, 0,
                           (const struct sockaddr *)recipient, sizeof *recipient);
    } while (sent < 0 && socket_call_interrupted());
    return sent == (int)length;
}

/* Un byte extra permette di rilevare il troncamento anche sui socket POSIX. */
static inline int receive_datagram(socket_udp sock, char data[MESSAGE_CAPACITY],
                                   struct sockaddr_in *sender)
{
    socket_length sender_length = sizeof *sender;
    int length = (int)recvfrom(sock, data, MESSAGE_CAPACITY, 0,
                              (struct sockaddr *)sender, &sender_length);
    if (length < 0) {
#ifdef _WIN32
        int error = WSAGetLastError();
        if (error == WSAEMSGSIZE || error == WSAECONNRESET)
            return -2;
#endif
        return -1;
    }
    if (length >= MESSAGE_CAPACITY)
        return -2;
    data[length] = '\0';
    return length;
}

#endif
