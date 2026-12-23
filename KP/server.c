#include "chat.h"
#include <time.h>
#include <errno.h>

#define LIMIT 256

static Message queue[LIMIT];
static int file;

static long long now(void) {
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

static void save(int i) {
    int size = sizeof(Message);
    if (pwrite(file, &queue[i], size, i * size) != size)
        exit(error("Не удалось записать очередь"));
}

static int send_to(const char *login, const Message *m) {
    char path[32];
    path_for(path, login);
    int fd = open_pipe(path, O_WRONLY | O_NONBLOCK);
    if (fd < 0)
        return 0;
    int sent = write(fd, m, sizeof(Message));
    close(fd);
    return sent == sizeof(Message);
}

static void reply(const char *login, const char *text, const char *name) {
    Message answer = {0};
    strcpy(answer.text, text);
    strcat(answer.text, name);
    send_to(login, &answer);
}

static void accept_message(Message m) {
    if (!valid(m.from) || m.text[512] != 0)
        return;
    if (m.to[0] == 0) {
        reply(m.from, "Вы вошли как ", m.from);
        return;
    }
    if (!valid(m.to) || !m.text[0] || m.delay < 0 || m.delay > 31536000) {
        reply(m.from, "Ошибка в сообщении", "");
        return;
    }
    if (m.delay == 0 && send_to(m.to, &m)) {
        reply(m.from, "Отправлено для ", m.to);
        return;
    }

    for (int i = 0; i < LIMIT; i++) {
        if (queue[i].from[0] == 0) {
            queue[i] = m;
            queue[i].delay = now() + m.delay * 1000;
            save(i);
            if (m.delay > 0)
                reply(m.from, "Запланировано для ", m.to);
            else
                reply(m.from, "Недоступен, оставлено в очереди для ", m.to);
            return;
        }
    }
    reply(m.from, "Очередь заполнена, письмо не принято", "");
}

static void check_queue(void) {
    long long current = now();
    for (int i = 0; i < LIMIT; i++) {
        Message *m = &queue[i];
        if (m->from[0] && m->delay <= current && send_to(m->to, m)) {
            memset(m, 0, sizeof(Message));
            save(i);
        }
    }
}

int main(void) {
    signal(SIGPIPE, SIG_IGN);
    umask(0077);
    if (mkdir(DIR, 0700) < 0 && errno != EEXIST)
        return error("Не удалось создать каталог");
    if (chdir(DIR) < 0)
        return error("Не удалось открыть каталог");

    file = open("queue.bin", O_RDWR | O_CREAT | O_NOFOLLOW, 0600);
    if (file < 0 || flock(file, LOCK_EX | LOCK_NB) < 0)
        return error("Очередь недоступна или сервер уже запущен");
    int bytes = read(file, queue, sizeof queue);
    if (bytes < 0 || bytes % sizeof(Message) != 0)
        return error("Ошибка чтения очереди");

    for (int i = 0; i < LIMIT; i++) {
        Message *m = &queue[i];
        if (m->from[0] && (!valid(m->from) || !valid(m->to) || m->text[512]))
            return error("Повреждён файл очереди");
    }

    if (mkfifo(SERVER, 0600) < 0 && errno != EEXIST)
        return error("Не удалось создать канал");
    int fd = open_pipe(SERVER, O_RDWR);
    if (fd < 0)
        return error("Не удалось открыть канал");
    const char *ready = "Сервер запущен. Для выхода Ctrl+C\n";
    write(1, ready, strlen(ready));

    struct pollfd input = {fd, POLLIN, 0};
    while (1) {
        int n = poll(&input, 1, 100);
        if (n < 0)
            return error("Ошибка poll");
        if (n > 0) {
            Message m;
            if (read(fd, &m, sizeof m) != sizeof m)
                return error("Ошибка чтения запроса");
            accept_message(m);
        }
        check_queue();
    }
}
