//Компиляция: gcc -std=c11 -Wall -Wextra -Wpedantic main.c -o server

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <errno.h>

#define BUFFER_SIZE 1024
volatile sig_atomic_t was_sighup = 0, was_sigterm = 0;

void signal_handler(int s) {
    if (s == SIGHUP)
        was_sighup = 1;
    else if (s == SIGTERM)
        was_sigterm = 1;
}

int main(void) {

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1)  {
        perror("socket");
        return EXIT_FAILURE;
    }

    if (server_fd >= FD_SETSIZE) {
	fprintf(stderr, "Дескриптор сервера слишком большой.\n");
	close(server_fd);
	return EXIT_FAILURE;
    }

    int reuse = 1;

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) == -1) {
        perror("setsockopt");
        close(server_fd);
        return EXIT_FAILURE;
    }

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(6767);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    if (listen(server_fd, 16) == -1) {
        perror("listen");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("Сервер запущен. Ожидание подключений...\n");

    sigset_t block_mask;
    sigset_t original_mask;
    sigset_t wait_mask;

    sigemptyset(&block_mask);
    sigaddset(&block_mask, SIGHUP);
    sigaddset(&block_mask, SIGTERM);

    if (sigprocmask(SIG_BLOCK, &block_mask, &original_mask) == -1) {
        perror("sigprocmask");
        close(server_fd);
        return EXIT_FAILURE;
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));

    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGHUP, &sa, NULL) == -1 || sigaction(SIGTERM, &sa, NULL) == -1) {
        perror("sigaction");
        sigprocmask(SIG_SETMASK, &original_mask, NULL);
        close(server_fd);
        return EXIT_FAILURE;
    }

    wait_mask = original_mask;
    sigdelset(&wait_mask, SIGHUP);
    sigdelset(&wait_mask, SIGTERM);

    int client_fd = -1;
    char buffer[BUFFER_SIZE];
    int exit = EXIT_SUCCESS;

    while (!was_sigterm) {

        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(server_fd, &readfds);
        int watched_client_fd = client_fd;
        if (watched_client_fd != -1)
            FD_SET(watched_client_fd, &readfds);
        int max_fd = server_fd;
        if (watched_client_fd > max_fd)
            max_fd = watched_client_fd;

        int result = pselect(max_fd + 1, &readfds, NULL, NULL, NULL, &wait_mask);
        int pselect_error = (result == -1) ? errno : 0;

        if (was_sighup) {
            printf("Получен сигнал SIGHUP.\n");
            was_sighup = 0;
        }

        if (was_sigterm) {
            printf("Получен сигнал SIGTERM. Завершение работы...\n");
            break;
        }

	if (result == -1) {
    	    if (pselect_error == EINTR)
        	continue;

    	    errno = pselect_error;
    	    perror("pselect");
	    exit = EXIT_FAILURE;
    	    break;
	}

        if (FD_ISSET(server_fd, &readfds)) {

            int new_fd = accept(server_fd, NULL, NULL);
            if (new_fd == -1) {
                if (errno != EINTR)
                    perror("accept");
            }
            else {
                printf("Новое подключение...\n");

    		if (new_fd >= FD_SETSIZE) {
		    fprintf(stderr, "Дескриптор клиента слишком большой.\n");
	            close(new_fd);
                }

                else if (client_fd == -1) {
                    client_fd = new_fd;
                    printf("Клиент успешно подключился!\n");
                }

                else {
                    printf("Соединение отклонено.\n");
                    close(new_fd);
                }
            }
        }

        if (watched_client_fd != -1 && FD_ISSET(watched_client_fd, &readfds)) {

            ssize_t received = recv(watched_client_fd, buffer, BUFFER_SIZE, 0);
            if (received > 0)
                printf("Получено %zd байт.\n", received);
            else if (received == 0) {
                printf("Клиент отключился!\n");
                close(watched_client_fd);
                client_fd = -1;
            }
            else {
                if (errno == EINTR)
                    continue;
                perror("recv");
                close(watched_client_fd);
                client_fd = -1;
            }
        }
    }

    if (client_fd != -1)
        close(client_fd);
    close(server_fd);
    sigprocmask(SIG_SETMASK, &original_mask, NULL);
    printf("Сервер завершил работу.\n");
    return exit;
}
