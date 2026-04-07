#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

/* Initialize 5 stations with requested passengers*/
#define NUM_STATIONS 5
int station_has[NUM_STATIONS] = {500, 0, 0, 0, 0};
int passengers_off[NUM_STATIONS] = {0, 50, 100, 250, 100};

/* Use threads to represent 2 trains and mutex to prevent two trains stop at the same station at the same time */
pthread_t train_0, train_1;
pthread_mutex_t station_mutex[NUM_STATIONS];
pthread_mutex_t stdout_mutex; /* one thread prints at a time (shared STDOUT) */

/* Define the train structure */
typedef struct {
    int id;
    int capacity;
    int passengers;
} Train;

/* Function to represent the train running*/
// https://www.geeksforgeeks.org/linux-unix/mutex-lock-for-linux-thread-synchronization/
// https://stackoverflow.com/questions/16430108/what-does-it-mean-to-write-to-stdout-in-c/48551850#48551850

void *run_train(void *arg) {
    Train train = *(Train *)arg;
    int curr_station = 0;
    static int first_enter_printed = 0;

    while (1) {
        int next_station = curr_station;
        /* One train in a station; hold stdout for whole visit so sleeps don't let other threads interleave */
        pthread_mutex_lock(&station_mutex[curr_station]);
        pthread_mutex_lock(&stdout_mutex);

        /* First ENTERS in the whole run has no leading space; all later ENTERS match sample */
        if (!first_enter_printed) {
            printf("Train %d ENTERS Station %d\n", train.id, curr_station);
            first_enter_printed = 1;
        } else {
            printf("Train %d ENTERS Station %d\n", train.id, curr_station);
        }

        if (curr_station == 0) {
            if (station_has[0] == 0 && train.passengers == 0) {
                printf("Train %d LEAVES Station %d\n", train.id, curr_station);
                pthread_mutex_unlock(&stdout_mutex);
                pthread_mutex_unlock(&station_mutex[curr_station]);
                break;
            }

            printf("\tStation %d has %d passengers left to pick up\n", curr_station, station_has[curr_station]);
            printf("\tTrain %d is at Station %d and has %d/%d passengers\n",
                   train.id, curr_station, train.passengers, train.capacity);

            if (station_has[curr_station] > 0 && train.passengers < train.capacity) {
                int can_board = train.capacity - train.passengers;
                int boarding = (can_board < station_has[curr_station]) ? can_board : station_has[curr_station];
                printf("\t\tLoading passengers...\n");
                sleep(boarding / 10); /* ~10s per 100 passengers; keep stdout locked so output order stays fixed */
                station_has[curr_station] -= boarding;
                train.passengers += boarding;
                printf("\tTrain %d is at Station %d and has %d/%d passengers\n",
                       train.id, curr_station, train.passengers, train.capacity);
                printf("\tStation %d has %d passengers left to pick up\n", curr_station, station_has[curr_station]);
            } else {
                printf("\t\t<Nothing more to do>...\n");
                printf("\tTrain %d is at Station %d and has %d/%d passengers\n",
                       train.id, curr_station, train.passengers, train.capacity);
                printf("\tStation %d has %d passengers left to pick up\n", curr_station, station_has[curr_station]);
            }

            printf("Train %d LEAVES Station %d\n", train.id, curr_station);

            /* Done: no waiting passengers and empty train — exit (avoids spinning at Station 0) */
            if (station_has[0] == 0 && train.passengers == 0) {
                pthread_mutex_unlock(&stdout_mutex);
                pthread_mutex_unlock(&station_mutex[curr_station]);
                break;
            }
            if (train.passengers > 0) {
                next_station = 1;
            }
        } else {
            printf("\tStation %d has %d passengers left to arrive\n", curr_station, passengers_off[curr_station]);
            printf("\tTrain %d is at Station %d and has %d/%d passengers\n",
                   train.id, curr_station, train.passengers, train.capacity);

            if (passengers_off[curr_station] > 0 && train.passengers > 0) {
                if (train.passengers > passengers_off[curr_station]) {
                    int offloading = passengers_off[curr_station];
                    printf("\t\tUnloading passengers...\n");
                    sleep(offloading / 10);
                    train.passengers -= offloading;
                    passengers_off[curr_station] = 0;
                    printf("\tTrain %d is at Station %d and has %d/%d passengers\n",
                           train.id, curr_station, train.passengers, train.capacity);
                    printf("\tStation %d has %d passengers left to arrive\n", curr_station, passengers_off[curr_station]);
                } else {
                    int offloading = train.passengers;
                    printf("\t\tUnloading passengers...\n");
                    sleep(offloading / 10);
                    passengers_off[curr_station] -= offloading;
                    train.passengers = 0;
                    printf("\tTrain %d is at Station %d and has %d/%d passengers\n",
                           train.id, curr_station, train.passengers, train.capacity);
                    printf("\tStation %d has %d passengers left to arrive\n", curr_station, passengers_off[curr_station]);
                }
            } else if (train.passengers > 0) {
                printf("\t\t<Nothing more to do>...\n");
                printf("\tTrain %d is at Station %d and has %d/%d passengers\n",
                       train.id, curr_station, train.passengers, train.capacity);
                printf("\tStation %d has %d passengers left to arrive\n", curr_station, passengers_off[curr_station]);
            }

            if (train.passengers > 0) {
                next_station = curr_station + 1;
                if (next_station >= NUM_STATIONS) {
                    next_station = 1;
                }
            } else {
                next_station = curr_station - 1;
                if (next_station < 0) {
                    next_station = 0;
                }
            }

            printf("Train %d LEAVES Station %d\n", train.id, curr_station);
        }

        pthread_mutex_unlock(&stdout_mutex);
        pthread_mutex_unlock(&station_mutex[curr_station]);
        curr_station = next_station;
        sleep(1); /* travel between stations */
    }

    return NULL;
}

int main(){
    Train t0 = {0, 100, 0};
    Train t1 = {1, 50, 0};

    for (int i = 0; i < NUM_STATIONS; i++) {
        pthread_mutex_init(&station_mutex[i], NULL);
    }
    pthread_mutex_init(&stdout_mutex, NULL);

    pthread_create(&train_0, NULL, run_train, &t0);
    pthread_create(&train_1, NULL, run_train, &t1);

    pthread_join(train_0, NULL); /* wait until both trains exit */
    pthread_join(train_1, NULL);

    for (int i = 0; i < NUM_STATIONS; i++) {
        pthread_mutex_destroy(&station_mutex[i]);
    }
    pthread_mutex_destroy(&stdout_mutex);

    return 0;
}
