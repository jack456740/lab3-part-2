#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <unistd.h>
#include <time.h>

#define DEPOSITS 25
#define WITHDRAWS 25

void ChildProcess(int []); // Function prototype

int main()
{
    int ShmID;
    int *ShmPTR;
    pid_t pid;
    int status;

    srand(time(NULL));

    // Create shared memory for 2 integers: BankAccount and Turn
    ShmID = shmget(IPC_PRIVATE, 2 * sizeof(int), IPC_CREAT | 0666);
    if (ShmID < 0)
    {
        printf("*** shmget error ***\n");
        exit(1);
    }

    ShmPTR = (int *) shmat(ShmID, NULL, 0);
    if (*ShmPTR == -1)
    {
        printf("*** shmat error ***\n");
        exit(1);
    }

    // Initialize shared variables
    ShmPTR[0] = 0; // BankAccount
    ShmPTR[1] = 0; // Turn (0 = parent’s turn, 1 = child’s turn)
    printf("Shared memory initialized: BankAccount = %d, Turn = %d\n", ShmPTR[0], ShmPTR[1]);

    pid = fork();
    if (pid < 0)
    {
        printf("*** fork error ***\n");
        exit(1);
    }
    else if (pid == 0)
    {
        // Child process
        ChildProcess(ShmPTR);
        exit(0);
    }
    else
    {
        // Parent process
        int i;
        for (i = 0; i < DEPOSITS; i++)
        {
            sleep(rand() % 6); // sleep 0–5 seconds

            while (ShmPTR[1] != 0); // wait for Turn = 0 (parent's turn)

            int account = ShmPTR[0];
            if (account <= 100)
            {
                int balance = rand() % 101; // 0–100
                if (balance % 2 == 0)
                {
                    account += balance;
                    printf("Dear old Dad: Deposits $%d / Balance = $%d\n", balance, account);
                }
                else
                {
                    printf("Dear old Dad: Doesn't have any money to give\n");
                }
            }
            else
            {
                printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", account);
            }

            ShmPTR[0] = account; // write back to shared memory
            ShmPTR[1] = 1;       // give turn to child
        }

        wait(&status); // wait for child
        printf("Dear old Dad: All done!\n");

        shmdt((void *) ShmPTR);
        shmctl(ShmID, IPC_RMID, NULL);
        printf("Shared memory cleaned up.\n");
        exit(0);
    }
}

void ChildProcess(int SharedMem[])
{
    int i;
    srand(time(NULL) + getpid());

    for (i = 0; i < WITHDRAWS; i++)
    {
        sleep(rand() % 6); // sleep 0–5 seconds

        while (SharedMem[1] != 1); // wait for Turn = 1 (child's turn)

        int account = SharedMem[0];
        int balance = rand() % 51; // 0–50
        printf("Poor Student needs $%d\n", balance);

        if (balance <= account)
        {
            account -= balance;
            printf("Poor Student: Withdraws $%d / Balance = $%d\n", balance, account);
        }
        else
        {
            printf("Poor Student: Not Enough Cash ($%d)\n", account);
        }

        SharedMem[0] = account; // write back to shared memory
        SharedMem[1] = 0;       // give turn to parent
    }

    printf("Poor Student: All done!\n");
}
