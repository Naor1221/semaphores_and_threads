#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <semaphore.h>


char *PATH;
#define SIZE 6
struct args{
        int fd;
        int idx;
};
struct args arg[SIZE];

sem_t sem[SIZE];
void *read_file(void *arg){    

    struct args *arg_struct=arg;
    if(sem_wait(&sem[arg_struct->idx])!=0){
        perror("sem wait is failed");
        exit(EXIT_FAILURE);
    }      
    char buff_read[256]={0};
    ssize_t read_byts=0;
    read_byts=read(arg_struct->fd,buff_read,sizeof(buff_read)-1);
    if(read_byts<=0){
        perror("ERROR READING FILE");

        
    }
    else{
        buff_read[read_byts]=0;
        printf("%d)%s\n",arg_struct->idx,buff_read);
    }
    if(lseek(arg_struct->fd,0,SEEK_SET)==-1){
        perror("ERROR RETURNING TO START");
        exit(EXIT_FAILURE);        
    }
    if((arg_struct->idx+1)<SIZE){
        if(sem_post(&sem[arg_struct->idx+1])!=0){
            perror("sem post is failed");
            exit(EXIT_FAILURE);
        }
    }

    return NULL;
}
void *write_file(void *arg){

    struct args *arg_struct=arg;


    if(sem_wait(&sem[arg_struct->idx])!=0){
        perror("sem wait is failed");
        exit(EXIT_FAILURE);
    }   
    char message[]="hello world, I work with semaphore too!!";
    ssize_t written_byts=0;
    written_byts=write(arg_struct->fd,message,strlen(message));
    if(written_byts==-1){
        perror("ERROR WRITING FILE");
        exit(EXIT_FAILURE);

    }
    if(lseek(arg_struct->fd,0,SEEK_SET)==-1){
        perror("ERROR RETURNING TO START");
        exit(EXIT_FAILURE);        
    }
    if(sem_post(&sem[arg_struct->idx+1])!=0){
        perror("sem post is failed\n");
        exit(EXIT_FAILURE);
    }        
    return NULL;

}

int main(void) {
    setbuf(stdout, NULL);
    //code
    PATH=getenv("PWD");
    char buff[256]={0};
    strcpy(buff,PATH);
    strcat(buff,"/file.txt");
    int fd=open(buff,O_RDWR|O_CREAT|O_TRUNC,0644);
    if(fd==-1){
        perror("OPEN FILE WAS FAILED");
        exit(EXIT_FAILURE);
    }
    pthread_t tids[SIZE];
    
    arg[0].fd=fd;
    if(sem_init(&sem[0], 0, 1)!=0){
        perror("sem init was failed\n");
        exit(EXIT_FAILURE);

    }
    for(int i=1;i<SIZE;i++){
        if(sem_init(&sem[i], 0, 0)!=0){
            perror("sem init was failed\n");
            exit(EXIT_FAILURE);    
        } 

    }
    void *(*f)(void*);
    for(int i=0;i<SIZE;i++){
        if(i==0){
            f=write_file;        
        }
        else{
            f=read_file;        
        }
        arg[i].fd=fd;
        arg[i].idx=i;
        if(pthread_create(&(tids[i]),NULL,f,&arg[i])!=0){
            perror("ERROR CREATING THREAD");
            exit(EXIT_FAILURE);
        }

    }
    for(int i=0;i<SIZE;i++){
        pthread_join(tids[i],NULL);
    }
    for(int i=0;i<SIZE;i++){
        if(sem_destroy(&sem[i])!=0){
            printf("sem destory was failed\n");
            exit(EXIT_FAILURE);    
        }        
    }
    if(close(fd)!=0){
        perror("ERROR CLOSING FILE");
        exit(EXIT_FAILURE);
    }
    return 0;
}