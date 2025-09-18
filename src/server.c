#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8080
#define BUFFER_SIZE 2048
#define HTML_FILE "index.html"

void handle_client(int client_socket) {
    char buffer[BUFFER_SIZE];
    char response_header[512];
    char file_content[BUFFER_SIZE * 2];
    
    // Recebe a requisição do cliente
    ssize_t bytes_received = recv(client_socket, buffer, BUFFER_SIZE - 1, 0);
    if (bytes_received < 0) {
        perror("recv failed");
        close(client_socket);
        return;
    }
    buffer[bytes_received] = '\0';

    // Verifica se é uma requisição GET
    if (strstr(buffer, "GET ") != buffer) {
        const char *bad_request = "HTTP/1.1 400 Bad Request\r\n"
                                  "Content-Type: text/html; charset=UTF-8\r\n\r\n"
                                  "<html><body><h1>400 Bad Request</h1>"
                                  "<p>Este servidor só aceita requisições GET</p></body></html>";
        send(client_socket, bad_request, strlen(bad_request), 0);
        close(client_socket);
        return;
    }

    // Tenta abrir o arquivo HTML
    int file_fd = open(HTML_FILE, O_RDONLY);
    if (file_fd < 0) {
        // Arquivo não encontrado - 404
        const char *not_found = "HTTP/1.1 404 Not Found\r\n"
                                "Content-Type: text/html; charset=UTF-8\r\n\r\n"
                                "<html><body><h1>404 Not Found</h1>"
                                "<p>O arquivo solicitado não foi encontrado</p></body></html>";
        send(client_socket, not_found, strlen(not_found), 0);
    } else {
        // Arquivo encontrado - 200 OK
        const char *ok_header = "HTTP/1.1 200 OK\r\n"
                                "Content-Type: text/html; charset=UTF-8\r\n\r\n";
        send(client_socket, ok_header, strlen(ok_header), 0);

        // Lê e envia o conteúdo do arquivo
        ssize_t bytes_read;
        while ((bytes_read = read(file_fd, file_content, sizeof(file_content))) > 0) {
            send(client_socket, file_content, bytes_read, 0);
        }
        close(file_fd);
    }

    close(client_socket);
}

int main() {
    int server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    // Cria o socket do servidor
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Configura o endereço do servidor
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    // Associa o socket à porta
    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    // Coloca o socket em modo de escuta
    if (listen(server_socket, 5) < 0) {
        perror("listen failed");
        exit(EXIT_FAILURE);
    }

    printf("Servidor rodando na porta %d...\n", PORT);

    while (1) {
        // Aceita uma nova conexão
        client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
        if (client_socket < 0) {
            perror("accept failed");
            continue;
        }

        printf("Nova conexão aceita\n");
        handle_client(client_socket);
    }

    close(server_socket);
    return 0;
}
