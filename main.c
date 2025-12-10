#pragma comment(lib, "ws2_32.lib")

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <winsock2.h>
#include <ws2def.h>
#include <ws2ipdef.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PORT 8080
#define BACKLOG 10
#define BUFFER_SIZE 4096
#define WINSOCK_VERSION_MAJOR 2
#define WINSOCK_VERSION_MINOR 2
#define RECV_FLAGS 0
#define SEND_FLAGS 0

const char HTTP_200_RESPONSE[] = "HTTP/1.1 200 OK\r\n"
                                 "Content-Type: text/html; charset=UTF-8\r\n"
                                 "Connection: close\r\n"
                                 "\r\n"
                                 "<!DOCTYPE html>\r\n"
                                 "<html>\r\n"
                                 "<head><title>chttp</title></head>\r\n"
                                 "<body>\r\n"
                                 "<h1>Welcome to chttp</h1>\r\n"
                                 "<p>A minimal HTTP server in C</p>\r\n"
                                 "</body>\r\n"
                                 "</html>\r\n";

const char HTTP_404_RESPONSE[] = "HTTP/1.1 404 Not Found\r\n"
                                 "Content-Type: text/html; charset=UTF-8\r\n"
                                 "Connection: close\r\n"
                                 "\r\n"
                                 "<!DOCTYPE html>\r\n"
                                 "<html>\r\n"
                                 "<head><title>404 Not Found</title></head>\r\n"
                                 "<body>\r\n"
                                 "<h1>404 Not Found</h1>\r\n"
                                 "</body>\r\n"
                                 "</html>\r\n";

static void
handle_request(SOCKET client_socket)
{
  char buffer[BUFFER_SIZE] = { 0 };
  int bytes_received = 0;

  bytes_received = recv(client_socket, buffer, BUFFER_SIZE - 1, RECV_FLAGS);

  if (bytes_received == EXIT_SUCCESS) {
    fprintf(stderr, "connection closed by client (non-fatal)\n");
    return;
  }

  if (bytes_received == SOCKET_ERROR) {
    fprintf(stderr,
            "recv failed with error code: %d (non-fatal)\n",
            WSAGetLastError());
    return;
  }

  buffer[bytes_received] = '\0';
  fprintf(stdout, "Received request:\n%s", buffer);

  if (strncmp(buffer, "GET / ", 6) == 0 ||
      strncmp(buffer, "GET /index", 10) == 0) {
    if (send(client_socket,
             HTTP_200_RESPONSE,
             (int)sizeof(HTTP_200_RESPONSE) - 1,
             SEND_FLAGS) == SOCKET_ERROR) {
      fprintf(stderr,
              "send failed for 200 response with error code: %d (non-fatal)\n",
              WSAGetLastError());
    }
  } else if (send(client_socket,
                  HTTP_404_RESPONSE,
                  (int)sizeof(HTTP_404_RESPONSE) - 1,
                  SEND_FLAGS) == SOCKET_ERROR) {
    fprintf(stderr,
            "send failed for 404 response with error code: %d (non-fatal)\n",
            WSAGetLastError());
  }
}

int
main(void)
{
  WSADATA wsa_data = { 0 };
  SOCKET listen_socket = INVALID_SOCKET;
  SOCKET client_socket = INVALID_SOCKET;
  struct sockaddr_in6 server_addr = { 0 };

  fprintf(stdout, "chttp - Minimal HTTP Server\n");
  fprintf(stdout, "Starting server on port %d...\n", PORT);

  int wsa_result = WSAStartup(
    MAKEWORD(WINSOCK_VERSION_MAJOR, WINSOCK_VERSION_MINOR), &wsa_data);
  if (wsa_result != EXIT_SUCCESS) {
    fprintf(
      stderr, "WSAStartup failed with error code: %d (fatal)\n", wsa_result);
    return EXIT_FAILURE;
  }

  listen_socket = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
  if (listen_socket == INVALID_SOCKET) {
    fprintf(
      stderr, "socket failed with error code: %d (fatal)\n", WSAGetLastError());
    WSACleanup();
    return EXIT_FAILURE;
  }

  if (setsockopt(listen_socket,
                 IPPROTO_IPV6,
                 IPV6_V6ONLY,
                 (const char*)&(BOOL){ FALSE },
                 (int)sizeof(BOOL)) == SOCKET_ERROR) {
    fprintf(stderr,
            "setsockopt IPV6_V6ONLY failed with error code: %d (fatal)\n",
            WSAGetLastError());
    closesocket(listen_socket);
    WSACleanup();
    return EXIT_FAILURE;
  }

  if (setsockopt(listen_socket,
                 SOL_SOCKET,
                 SO_EXCLUSIVEADDRUSE,
                 (const char*)&(BOOL){ TRUE },
                 (int)sizeof(BOOL)) == SOCKET_ERROR) {
    fprintf(
      stderr,
      "setsockopt SO_EXCLUSIVEADDRUSE failed with error code: %d (non-fatal)\n",
      WSAGetLastError());
  }

  server_addr.sin6_family = AF_INET6;
  server_addr.sin6_addr = in6addr_any;
  server_addr.sin6_port = htons(PORT);

  if (bind(listen_socket,
           (struct sockaddr*)&server_addr,
           (int)sizeof(server_addr)) == SOCKET_ERROR) {
    fprintf(
      stderr, "bind failed with error code: %d (fatal)\n", WSAGetLastError());
    closesocket(listen_socket);
    WSACleanup();
    return EXIT_FAILURE;
  }

  if (listen(listen_socket, BACKLOG) == SOCKET_ERROR) {
    fprintf(
      stderr, "listen failed with error code: %d (fatal)\n", WSAGetLastError());
    closesocket(listen_socket);
    WSACleanup();
    return EXIT_FAILURE;
  }

  fprintf(stdout, "Server listening on http://[::1]:%d (IPv6)\n", PORT);
  fprintf(stdout, "Server listening on http://127.0.0.1:%d (IPv4)\n", PORT);
  fprintf(stdout, "Press Ctrl+C to stop...\n\n");

  while (TRUE) {
    client_socket = accept(listen_socket, NULL, NULL);
    if (client_socket == INVALID_SOCKET) {
      fprintf(stderr,
              "accept failed with error code: %d (non-fatal)\n",
              WSAGetLastError());
      continue;
    }

    handle_request(client_socket);

    closesocket(client_socket);
  }

  closesocket(listen_socket);
  WSACleanup();

  return EXIT_SUCCESS;
}