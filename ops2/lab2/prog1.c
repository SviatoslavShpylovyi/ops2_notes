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

typedef struct timespec timespec_t;


volatile sig_atomic_t Sig = 0;

void sethandler(void (*f)(int, siginfo_t *, void *), int sigNo)
{
    struct sigaction act;
    memset(&act, 0, sizeof(struct sigaction));
    act.sa_sigaction = f;
    act.sa_flags = SA_SIGINFO;
    if (-1 == sigaction(sigNo, &act, NULL))
        ERR("sigaction");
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
    }
}
void mq_handler(int sig, siginfo_t *info, void *p)
{
    Sig =1;
    mqd_t *pin;

    pin = (mqd_t *)info->si_value.sival_ptr;

    static struct sigevent notif;
    notif.sigev_notify = SIGEV_SIGNAL;
    notif.sigev_signo = SIGTERM;
    notif.sigev_value.sival_ptr = pin;
    if (mq_notify(*pin, &notif) < 0)
        ERR("mq_notify");
    char buf[20] = "TERM";
    for (;;)
    {
        if (mq_send(*pin, buf, sizeof(buf), 0) < 1)
        {
            if (errno == EAGAIN)
                break;
            else
                ERR("mq_receive");
        }
    }
}
void msleep(unsigned int milisec)
{
    time_t sec = (int)(milisec / 1000);
    milisec = milisec - (sec * 1000);
    timespec_t req = {0};
    req.tv_sec = sec;
    req.tv_nsec = milisec * 1000000L;
    if (nanosleep(&req, &req))
        ERR("nanosleep");
}

void child_work(mqd_t pin, mqd_t out)
{
    srand(getpid());
    printf("[{%d}] Worker ready!\n", getpid());
    int counter = 0;
    for (;;)
    {
        if (counter == 5)
        {
            break;
        }

        char name[20];
        double v1, v2;
        if (TEMP_FAILURE_RETRY(mq_receive(pin, name, sizeof(name), NULL)) < 1)
        {
            if (errno == EAGAIN)
            {
                msleep(50);
                continue;
            }
            else
            {
                ERR("mq_receive");
            }
        }
        if((strncmp(name, "TERM", 4))==0){
            printf("[%d]Terminating\n", getpid());
            mq_close(pin);
            mq_close(out);
        }
        sscanf(name, "%lf %lf", &v1, &v2);
        printf("[%d] Received [%f, %f]\n", getpid(), v1, v2);
        counter++;

        unsigned int rand_sleep = rand() % (2000 - 500 + 1) + 500;
        msleep(rand_sleep);

        char out_msg[20];
        snprintf(out_msg, sizeof(out_msg), "%lf", v1 + v2);
        printf("[%d] The Result is %lf work left %d\n", getpid(), v1 + v2, counter);

        if (mq_send(out, out_msg, sizeof(out_msg), 1) == -1)
        {
            if (errno == EAGAIN)
            {
                printf("The result queue is full, continue\n");
                continue;
            }
            else
            {
                ERR("mq_send");
            }
        }

        msleep(100);
    }

    printf("[{%d}] Exits!\n", getpid());
    mq_close(pin);
    mq_close(out);
}

void parent_work(mqd_t fd, int counter, int T1, int T2, mqd_t q_out [])
{

    printf("%d\n", counter);
    int messages = 5 * counter;
    while (messages > 0)
    {
        unsigned int rand_sleep = rand() % (T2 - T1 + 1) + T1;
        msleep(rand_sleep);

        double rand_num = ((double)rand() / RAND_MAX) * 100.0;
        double rand_num1 = ((double)rand() / RAND_MAX) * 100.0;
        char name[20];
        snprintf(name, sizeof(name), "%lf %lf", rand_num, rand_num1);

        if (TEMP_FAILURE_RETRY(mq_send(fd, name, sizeof(name), 0)) == -1)
        {
            if (errno == EAGAIN)
            {
                printf("The Queue is full, continue\n");
                continue;
            }
            else
            {
                ERR("mq_send");
            }
        }
        else
        {
            messages--;
            printf("New task queued: [{%lf}, {%lf}] Tasks left %d\n", rand_num, rand_num1, messages);
        }
        if(Sig){
            return;
        }
        msleep(400);
        char buf[20];
        long int res;
        int i = 0;
        for(;;){
            if((res = (TEMP_FAILURE_RETRY(mq_receive(q_out[i],buf,20,NULL))))==-1){
                if(errno = EAGAIN){
                    if(i==counter-1){
                        i=0;
                    }
                    else{
                        i++;
                    }
                    continue;
                }
                else{
                    ERR("mq_receive");
                }
                
            }
            if(res ==20){
                break;
            };
            if(i==counter-1){
                i=0;
            }
            else{
                i++;
            }
            
        }
        printf("SERVER RECEIVED %s\n", buf);
    }
        
}

    // Close and unlink the result queues


void create_children(int n, mqd_t fd, int T1, int T2, mqd_t* child_q)
{
    int counter = n;
    for(int i =0; i<n; i++) 
    {
        switch (fork())
        {
        case 0:
            for(int j = 0; j<n; j++){
                if(j!=i){
                    mq_close(child_q[j]);
                }
            }
            child_work(fd,child_q[i]);
            exit(EXIT_SUCCESS);
        case -1:
            ERR("fork()");
        }
    }
    msleep(100);
    printf("the server_starts to operate on counter %d\n", counter);
    parent_work(fd, counter, T1, T2, child_q);
    for(int i =0; i<n; i++){
        char name[30];
        snprintf(name, 30, "/result_queue_%d_%d", getpid(), i);
    mq_unlink(name);
    }
}

int main(int argc, char **argv)
{
    if (argc != 4)
    {
        fprintf(stderr, "USAGE: <program> <num_workers> <T1> <T2>\n");
        exit(EXIT_FAILURE);
    }

    int T1 = atoi(argv[2]);
    int T2 = atoi(argv[3]);
    int n = atoi(argv[1]);

    if (n < 2 || n > 20 || T1 > T2 || T1 < 100 || T1 > 5000 || T2 < 100 || T2 > 5000)
    {
        fprintf(stderr, "USAGE: <program> <num_workers> <T1> <T2>\n");
        exit(EXIT_FAILURE);
    }

    char name[50];
    snprintf(name, sizeof(name), "/task_queue_%d", getpid()); // Ensure valid characters
    printf("[%d]The Server queue is %s\n",getpid(), name);


    mqd_t child_q[n];//
    struct mq_attr attr1 = {};
    attr1.mq_maxmsg = 1;
    attr1.mq_msgsize = 20;
    for(int i =0; i<n; i++){//
        char name[30];
        snprintf(name, 30, "/result_queue_%d_%d", getpid(), i);
        printf("%s is created \n", name);
         // At least size of `name` buffer
        if ((child_q[i] = TEMP_FAILURE_RETRY(mq_open(name, O_RDWR | O_NONBLOCK | O_CREAT | O_EXCL, 0600, &attr1))) == (mqd_t)-1)
            ERR("mq_open");
        }//


    if (mq_unlink(name) && errno != ENOENT)
        ERR("mq unlink");

    mqd_t pin;
    struct mq_attr attr = {};
    attr.mq_maxmsg = 1;
    attr.mq_msgsize = 20; // At least size of `name` buffer
    if ((pin = TEMP_FAILURE_RETRY(mq_open(name, O_RDWR | O_NONBLOCK | O_CREAT | O_EXCL, 0600, &attr))) == (mqd_t)-1)
        ERR("mq_open");
    // sethandler(sigchld_handler, SIGCHLD);
    // sethandler(mq_handler, SIGTERM);
    // static struct sigevent noti;
    // noti.sigev_notify = SIGEV_SIGNAL;
    // noti.sigev_signo = SIGRTMIN;
    // noti.sigev_value.sival_ptr = &pin;
    // if (mq_notify(pin, &noti) < 0)
    //     ERR("mq_notify");
    


    printf("Server is starting...\n");
    
    sethandler(sigchld_handler, SIGCHLD);
    sethandler(mq_handler, SIGRTMIN);
    // static struct sigevent noti;
    // noti.sigev_notify = SIGEV_SIGNAL;
    // noti.sigev_signo = SIGTERM;
    // noti.sigev_value.sival_ptr = &pin;
    // if (mq_notify(pin, &noti) < 0)
    //     ERR("mq_notify");
    printf("children\n");
    create_children(n, pin, T1, T2 , child_q);

    while (wait(NULL) > 0)
    {
        ;
    }
    printf("All child processes have finished.\n");
    mq_close(pin);

    if (mq_unlink(name))
        ERR("mq unlink");

    return 0; // ad the proper notification on the receiving of the sigint signal 
}
