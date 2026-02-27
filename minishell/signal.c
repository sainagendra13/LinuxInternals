#include "main.h"
void signal_handler(int sig)
{
    if(foreground_pid>0)
    {
        kill(-foreground_pid,sig);
    }
    else write(STDOUT_FILENO, "\n", 1);
}
void show_jobs()
{
    JobNode *curr=head;
    if(!curr)
    {
        printf(" No background jobs.\n");
        return;
    }
    while(curr)
    {
        printf("[%d] %d %-10s\n", curr->job_id,curr->pid,((curr->status==1)? "Stopped" : "Running" ));
        curr=curr->next;
    }
}

JobNode* find_job_by_id(int id) {
    JobNode *curr = head;
    while (curr && curr->job_id != id) curr = curr->next;
    return curr;
}
void add_job(pid_t pid, int status)
{
    JobNode *new=malloc(sizeof(JobNode));
    if(!new) return;
    new->job_id=next_id++;
    new->pid=pid;
    new->status=status;
    new->next=head;
    head=new;

}

void remove_job(pid_t pid)
{
    JobNode *curr=head;
    JobNode *prev=NULL;
    if(curr==NULL) return;
    while(curr!=NULL && curr->pid!=pid)
    {
        prev=curr;
        curr=curr->next;
    }
    if(curr==NULL) return;
    if(prev==NULL)
    {
        head=curr->next;
    }
    else{
        prev->next=curr->next;
    }
    free(curr);
}

void foreground(char **args)
{
    if(args[1]==NULL)
    {
        fprintf(stderr,"Usage: fg <job_id>\n");
        return;
    }
    int id=atoi(args[1]);
    JobNode *job=find_job_by_id(id);
    if(!job)
    {
        fprintf(stderr,"fg : %d no such job found\n",id);
        return;
    }
    pid_t pid=job->pid;

      //remove from the job as it has moved to foreground
    remove_job(pid);

    // Give terminal control to job
    tcsetpgrp(STDIN_FILENO, pid);

    kill(-pid,SIGCONT); //Resuming if it has stopped
    foreground_pid=pid;

  

    int status;
    waitpid(pid, &status, WUNTRACED);

       // Take back terminal control
    tcsetpgrp(STDIN_FILENO, getpgrp());

    
    if (WIFSTOPPED(status)) {
        // If user presses Ctrl+Z again, put it back in the list
        add_job(pid, 1);
    }

 

    foreground_pid=0;
}

void background(char **args)
{
    if(args[1]==NULL)
    {
        fprintf(stderr,"Usage: bg <job_id>\n");
        return;
    }
    int id=atoi(args[1]);
    JobNode *job=find_job_by_id(id);
    if(!job)
    {
        fprintf(stderr, "minishell: bg: %d: no such job\n", id);
        return;
    }
    kill(-job->pid,SIGCONT);
    job->status=0; //Now job is running in  background
    printf("Job ID: %d with Job Pid: %d runnning in background\n",job->job_id,job->pid);
}