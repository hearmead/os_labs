#include "chat.h"
#include <errno.h>

static char login[25];

static void print(const char *text) {
    write(1, text, strlen(text));
}

static int read_line(char *line, int size) {
    int n = 0;
    char c;
    while (read(0, &c, 1) == 1) {
        if (c == '\n')
            break;
        if (n < size)
            line[n++] = c;
    }
    if (n >= size)
        return -1;
    line[n] = 0;
    return n;
}

static int parse(char *line, Message *m) {
    char *command = strtok(line, " ");
    if (command == NULL)
        return 0;
    if (strcmp(command, "/after") == 0) {
        char *seconds = strtok(NULL, " ");
        if (!seconds || strspn(seconds, "0123456789") != strlen(seconds))
            return 0;
        m->delay = strtol(seconds, NULL, 10);
        if (m->delay < 1 || m->delay > 31536000)
            return 0;
    } else if (strcmp(command, "/msg") != 0) {
        return 0;
    }
    char *to = strtok(NULL, " ");
    char *text = strtok(NULL, "\n");
    if (!to || !text || strlen(text) > 512 || strspn(text, " \t") == strlen(text))
        return 0;
    if (strcmp(to, "@me") == 0)
        to = login;
    if (!valid(to))
        return 0;
    strcpy(m->from, login);
    strcpy(m->to, to);
    strcpy(m->text, text);
    return 1;
}

int main(int argc, char **argv) {
    if (argc == 1) {
        print("Логин: ");
        if (read_line(login, sizeof login) <= 0 || !valid(login))
            return error("Неверный логин");
    } else if (argc == 2 && valid(argv[1])) {
        strcpy(login, argv[1]);
    } else {
        return error("Пример запуска: ./client bob");
    }

    signal(SIGPIPE, SIG_IGN);
    if (chdir(DIR) < 0)
        return error("Сначала запустите сервер");
    int server = open_pipe(SERVER, O_WRONLY | O_NONBLOCK);
    if (server < 0)
        return error("Сервер недоступен");

    char path[32];
    path_for(path, login);
    if (mkfifo(path, 0600) < 0 && errno != EEXIST)
        return error("Не удалось создать личный канал");
    int inbox = open_pipe(path, O_RDWR);
    if (inbox < 0 || flock(inbox, LOCK_EX | LOCK_NB) < 0)
        return error("Логин занят или канал недоступен");

    Message hello = {0};
    strcpy(hello.from, login);
    if (write(server, &hello, sizeof hello) != sizeof hello)
        return error("Не удалось войти");

    const char *help = "/msg логин текст\n/after секунды логин текст\n"
                       "/after 5 @me Напоминание\n/help\n/quit\n";
    print(help);
    char line[640];
    int n = 0;
    int waiting = 1;
    while (1) {
        struct pollfd fds[3] = {{inbox, POLLIN, 0}, {0, POLLIN, 0}, {server, 0, 0}};
        if (waiting)
            fds[1].fd = -1;
        if (poll(fds, 3, 5000) < 0 || fds[2].revents)
            return error("Соединение с сервером потеряно");

        if (fds[0].revents) {
            Message m;
            if (read(inbox, &m, sizeof m) != sizeof m)
                return error("Ошибка чтения");
            m.from[24] = 0;
            m.text[512] = 0;
            if (m.from[0]) {
                print("[");
                print(m.from);
                print("] ");
            } else {
                waiting = 0;
            }
            print(m.text);
            print("\n");
        } else if (waiting) {
            return error("Сервер не ответил");
        }

        if (fds[1].revents) {
            char c;
            int count = read(0, &c, 1);
            if (count < 0)
                return error("Ошибка ввода");
            if (count == 0 && n == 0)
                break;
            if (count == 1 && c != '\n') {
                if (n < 640)
                    line[n++] = c;
                continue;
            }
            if (n == 640) {
                n = 0;
                print("Слишком длинная строка\n");
                continue;
            }
            line[n] = 0;
            n = 0;
            if (line[0] == 0)
                continue;
            if (strcmp(line, "/quit") == 0)
                break;
            if (strcmp(line, "/help") == 0) {
                print(help);
                continue;
            }
            Message m = {0};
            if (!parse(line, &m)) {
                print("Ошибка команды. Введите /help\n");
                continue;
            }
            if (write(server, &m, sizeof m) != sizeof m)
                return error("Не удалось отправить запрос");
            waiting = 1;
        }
    }
    close(inbox);
    close(server);
    return 0;
}
