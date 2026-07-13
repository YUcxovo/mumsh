#include "../include/jobs.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "../include/util.h"

#define INITIAL_JOBS_CAPACITY 8
#define INITIAL_HISTORY_CAPACITY 8

static int add_to_history(int job_id, const char *command_line);

static job_manager_t *get_job_manager(void) {
    static job_manager_t job_mgr = {NULL, 0, 0, {NULL, 0, 0}, 1};
    return &job_mgr;
}

void jobs_init(void) {
    job_manager_t *mgr = get_job_manager();
    if (mgr->jobs != NULL) {
        return;
    }

    mgr->capacity = INITIAL_JOBS_CAPACITY;
    mgr->jobs = (job_t *)calloc(mgr->capacity, sizeof(job_t));
    if (mgr->jobs == NULL) {
        return;
    }
    mgr->count = 0;
    mgr->next_job_id = 1;
}

int jobs_add(const pid_t *pids, size_t count, const char *cmdline) {
    if (pids == NULL || count == 0 || cmdline == NULL) {
        return -1;
    }

    job_manager_t *mgr = get_job_manager();
    if (mgr->jobs == NULL) {
        jobs_init();
    }

    if (mgr->count >= mgr->capacity) {
        job_t *new_jobs = (job_t *)realloc(mgr->jobs,
                                           mgr->capacity * 2 * sizeof(job_t));
        if (new_jobs == NULL) {
            return -1;
        }

        for (size_t i = mgr->capacity; i < mgr->capacity * 2; i++) {
            memset(&new_jobs[i], 0, sizeof(job_t));
        }

        mgr->jobs = new_jobs;
        mgr->capacity *= 2;
    }

    job_t *job = &mgr->jobs[mgr->count];
    job->job_id = mgr->next_job_id++;
    job->pid = pids[count - 1];

    job->pids = (pid_t *)calloc(count, sizeof(pid_t));
    if (job->pids == NULL) {
        return -1;
    }
    memcpy(job->pids, pids, count * sizeof(pid_t));
    job->pid_count = count;

    job->command_line = xstrdup(cmdline);
    if (job->command_line == NULL) {
        free(job->pids);
        return -1;
    }

    job->status = JOB_RUNNING;
    mgr->count++;

    return job->job_id;
}

void jobs_update_status(void) {
    job_manager_t *mgr = get_job_manager();
    if (mgr->jobs == NULL) {
        return;
    }

    for (size_t i = 0; i < mgr->count; i++) {
        job_t *job = &mgr->jobs[i];

        if (job->status == JOB_RUNNING) {
            bool all_processes_done = true;

            for (size_t pid_index = 0; pid_index < job->pid_count; pid_index++) {
                pid_t pid = job->pids[pid_index];
                if (pid == 0) {
                    continue;
                }

                int status = 0;
                pid_t result = waitpid(pid, &status, WNOHANG);

                if (result == pid || (result == -1 && errno == ECHILD)) {
                    job->pids[pid_index] = 0;
                } else {
                    all_processes_done = false;
                }
            }

            if (all_processes_done) {
                job->status = JOB_DONE;
            }
        }
    }
}

void jobs_list(void) {
    job_manager_t *mgr = get_job_manager();

    jobs_cleanup_done();

    for (size_t i = 0; i < mgr->history.count; i++) {
        const completed_job_record_t *record = &mgr->history.records[i];
        printf("[%d] done %s\n", record->job_id, record->command_line);
    }

    if (mgr->jobs != NULL) {
        for (size_t i = 0; i < mgr->count; i++) {
            const job_t *job = &mgr->jobs[i];
            if (job->status == JOB_RUNNING) {
                printf("[%d] running %s\n", job->job_id, job->command_line);
            }
        }
    }
}

void jobs_cleanup_done(void) {
    job_manager_t *mgr = get_job_manager();
    if (mgr->jobs == NULL) {
        return;
    }

    size_t write_index = 0;

    for (size_t read_index = 0; read_index < mgr->count; read_index++) {
        job_t *job = &mgr->jobs[read_index];

        if (job->status == JOB_DONE) {
            add_to_history(job->job_id, job->command_line);

            if (job->pids != NULL) {
                free(job->pids);
            }
            if (job->command_line != NULL) {
                free(job->command_line);
            }
            memset(job, 0, sizeof(job_t));
        } else {
            if (write_index != read_index) {
                mgr->jobs[write_index] = mgr->jobs[read_index];
                memset(&mgr->jobs[read_index], 0, sizeof(job_t));
            }
            write_index++;
        }
    }

    mgr->count = write_index;
}

void jobs_cleanup_all(void) {
    job_manager_t *mgr = get_job_manager();

    if (mgr->jobs != NULL) {
        for (size_t i = 0; i < mgr->count; i++) {
            job_t *job = &mgr->jobs[i];

            if (job->pids != NULL) {
                free(job->pids);
            }
            if (job->command_line != NULL) {
                free(job->command_line);
            }
        }
        free(mgr->jobs);
    }

    if (mgr->history.records != NULL) {
        for (size_t i = 0; i < mgr->history.count; i++) {
            if (mgr->history.records[i].command_line != NULL) {
                free(mgr->history.records[i].command_line);
            }
        }
        free(mgr->history.records);
    }

    memset(mgr, 0, sizeof(job_manager_t));
}

static int add_to_history(int job_id, const char *command_line) {
    job_manager_t *mgr = get_job_manager();

    if (mgr->history.count >= mgr->history.capacity) {
        size_t new_capacity = mgr->history.capacity == 0 ? INITIAL_HISTORY_CAPACITY : mgr->history.capacity * 2;
        completed_job_record_t *new_records = (completed_job_record_t *)realloc(
            mgr->history.records, new_capacity * sizeof(completed_job_record_t));
        if (new_records == NULL) {
            return -1;
        }
        mgr->history.records = new_records;
        mgr->history.capacity = new_capacity;
    }

    completed_job_record_t *record = &mgr->history.records[mgr->history.count];
    record->job_id = job_id;
    record->command_line = xstrdup(command_line);
    if (record->command_line == NULL) {
        return -1;
    }

    mgr->history.count++;
    return 0;
}
