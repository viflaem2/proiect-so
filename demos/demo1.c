// Granat Andrei
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
#include <sys/wait.h>
#include <limits.h>
#include <signal.h>
#include "monitor.h"
#define NR_PROCESE 8

void merge(int *src, int *dst, int left, int mid, int right) {
    int i = left, j = mid, k = left;
    while (i < mid && j < right){
        if (src[i] <= src[j])
            dst[k++] = src[i++];
        else
            dst[k++] = src[j++];
    }
    while (i < mid)
        dst[k++] = src[i++];

    while (j < right)
        dst[k++] = src[j++];
}

int main(int argc,char *argv[]){
if(argc < 2){
    printf("Trebuie introdus cel putin un numar.\n");
    return 1;
}
int n=argc-1;
int *a=mmap(NULL,(n+2)*sizeof(int),PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);
if(a == MAP_FAILED){
    printf("Eroare la alocarea vectorului.\n");
    return 1;
}
for(int i=0;i<n;i++){
    char *end;
    long long x=strtoll(argv[i+1],&end,10);
    if(end==argv[i+1] || *end!='\0' || x<INT_MIN || x>INT_MAX){
        printf("Numar invalid: %s\n",argv[i+1]);
        munmap(a, (n+2)*sizeof(int));
        return 1;
    }
    a[i]=(int)x;
}
monitor *m = monitor_create("/monitor", 2);
if(m==NULL){
    printf("Eroare la crearea monitorului.\n");
    munmap(a, (n+2)*sizeof(int));
    return 1;
}
pid_t copii[NR_PROCESE];
for(int proces=0;proces<NR_PROCESE;proces++){
    pid_t pid=fork();
    if(pid==-1){
        printf("Procesul %d nu a putut fi creat.\n",proces+1);
        for(int i=0;i<proces;i++)
            kill(copii[i],SIGTERM);
        for(int i=0;i<proces;i++)
            waitpid(copii[i],NULL,0);
        munmap(a,(n+2)*sizeof(int));
        monitor_destroy(m);
        return 1;
    }
	if(pid==0){
	    int etapa=0;
	    for(int lungime=1;lungime<n;lungime*=2){
	        int aux[n];
	        for(int left=proces*2*lungime;left<n;left+=NR_PROCESE*2*lungime){
			    int mid=left+lungime;
			    if(mid>n)
				    mid=n;
		    	int right=left+2*lungime;
			    if(right>n)
				    right=n;
			    merge(a,aux,left,mid,right);
			    for(int i=left;i<right;i++)
				    a[i]=aux[i];
			    }
		    monitor_enter(m);
		    a[n]++;
		    monitor_signal(m, 0);
		    while(a[n+1] == etapa)
                monitor_wait(m, 1);
            etapa++;
		    monitor_leave(m);
		    }
		monitor_close(m);
		_exit(0);
		}
		copii[proces] = pid;
	}
for(int lungime=1;lungime<n;lungime*=2){
    monitor_enter(m);
    while(a[n]<NR_PROCESE)
		monitor_wait(m, 0);
    a[n]=0;
    a[n+1]++;
    monitor_broadcast(m, 1);
    monitor_leave(m);
}
for(int i=0;i<NR_PROCESE;i++)
    wait(NULL);
for(int i=0;i<n;i++)
	printf("%d ",a[i]);
printf("\n");
munmap(a,(n+2)*sizeof(int));
monitor_destroy(m);
return 0;
}
