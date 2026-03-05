#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include <string.h>
#define ERR(source) \
    (fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), perror(source), kill(0, SIGKILL), exit(EXIT_FAILURE))
#define MAX_NUM 10
typedef struct timespec timespec_t;
volatile sig_atomic_t children_left = 0;
volatile sig_atomic_t flag = 1;
typedef struct details{
    int num;
    char name;
    char * description;
} details_t;
void sethandler(void (*f)(int, siginfo_t *, void *), int sigNo)
{
    struct sigaction act;
    memset(&act, 0, sizeof(struct sigaction));
    act.sa_sigaction = f;
    act.sa_flags = SA_SIGINFO;
    if (-1 == sigaction(sigNo, &act, NULL))
        ERR("sigaction");
}

void mq_handler(int sig, siginfo_t *info, void *p)
{
    mqd_t *pin;

    pin = (mqd_t *)info->si_value.sival_ptr;

    static struct sigevent notif;
    notif.sigev_notify = SIGEV_SIGNAL;
    notif.sigev_signo = SIGRTMIN;
    notif.sigev_value.sival_ptr = pin;
    if (mq_notify(*pin, &notif) < 0)
        ERR("mq_notify");

    flag+=1;
}
void sigchld_handler(int sig, siginfo_t *s, void *p)
{
    pid_t pid;
    for (;;)
    {
        pid = waitpid(0, NULL, WNOHANG);
        if (pid == 0)
            return;
        if (pid <= 0)
        {
            if (errno == ECHILD)
                return;
            ERR("waitpid");
        }
        children_left--;
    }
}
void child_start_work(mqd_t pin, int id){
    printf("[%d] I have the pin %d\n", getpid(), pin);
    while(flag!= id){}
    details_t det ={};
    mq_receive(pin, (char*)&det, sizeof(details_t), NULL);
    printf(" the DETAIL IS %c %d %s\n", det.name,det.num,det.description);
}
void create_workers(int n , mqd_t pin ){
    for(int i =0; i<n; i++){
        switch (fork())
        {
        case 0:
            child_start_work(pin,i);
            mq_close(pin);
            exit(0);
        
        case -1:
          ERR("fork()");
        }
    }
    printf("[%d]I am the parent \n", getpid());
    static struct sigevent noti;
    noti.sigev_notify = SIGEV_SIGNAL;
    noti.sigev_signo = SIGRTMIN;
    noti.sigev_value.sival_ptr = &pin;
    if (mq_notify(pin, &noti) < 0)
        ERR("mq_notify");
    mq_notify(pin, &noti);
    details_t ni ={};
    ni.name = 'C';
    ni.num = (rand()%13)+1;
    ni.description = " nice";
    if (TEMP_FAILURE_RETRY(mq_send(pin, (const char *)&ni, sizeof(details_t), 0)))
        ERR("mq_send");
    //n--;
    // while (n)
    // {
    // }

}
int main(int argc, char**argv){
    mq_unlink("/pipe1");
    int n = atoi(argv[1]);
    struct mq_attr attr = {};
    attr.mq_maxmsg = 10;
    attr.mq_msgsize = sizeof(details_t);
    mqd_t pin;
    if ((pin = TEMP_FAILURE_RETRY(mq_open("/pipe1", O_RDWR | O_NONBLOCK | O_CREAT, 0600, &attr))) == (mqd_t)-1)
        ERR("mq_open in");
    printf("I have the %d\n", pin);
    sethandler(sigchld_handler, SIGCHLD);
    sethandler(mq_handler, SIGRTMIN);
    create_workers(n, pin);
    while((wait(NULL))>0){
        ;
    }
    mq_close(pin);
    mq_unlink("/pipe1");
    // OK so for now let's create children and they will open  the files accordingly
}