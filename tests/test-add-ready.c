/*
 * EPOLL_CTL_ADD of an fd that is already readable, from another thread, while this thread is in
 * epoll_wait(): the wait must return the fd at once, not at its timeout.
 * Build: qcc -Vgcc_ntox86_64 -Ipublic tests/test-add-ready.c -L<dir of libepoll.so> -lepoll
 */
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <sys/epoll.h>

static double now_s(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static int ep, p[2];
static void *add_later(void *a)
{
	(void)a;
	usleep(50000);
	struct epoll_event ev = {.events = EPOLLIN, .data.fd = p[0]};
	epoll_ctl(ep, EPOLL_CTL_ADD, p[0], &ev);
	return NULL;
}
int main(void)
{
	struct epoll_event out[2];
	ep = epoll_create1(0);
	if (ep < 0 || pipe(p)) return 2;
	(void)write(p[1], "r", 1);              /* ready before it is added */
	pthread_t t;
	pthread_create(&t, NULL, add_later, NULL);
	double t0 = now_s();
	int n = epoll_wait(ep, out, 2, 3000);    /* -1 would never return; 3 s shows it */
	double dt = now_s() - t0;
	pthread_join(t, NULL);
	printf("n=%d after %.3f s (expected n=1 after ~0.05 s)\n", n, dt);
	return (n == 1 && dt < 0.5) ? 0 : 1;
}
