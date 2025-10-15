#include "../include/jobs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "../include/util.h"

#define INITIAL_JOBS_CAPACITY 8

static job_manager_t g_job_mgr = {NULL, 0, 0, 1};

void jobs_init(void) {
    if (g_job_mgr.jobs != NULL) {
        return;
    }

    g_job_mgr.capacity = INITIAL_JOBS_CAPACITY;
    g_job_mgr.jobs = (job_t *)calloc(g_job_mgr.capacity, sizeof(job_t));
    g_job_mgr.count = 0;
    g_job_mgr.next_job_id = 1;
}

int jobs_add(pid_t *pids, size_t count, const char *cmdline) {
    if (pids == NULL || count == 0 || cmdline == NULL) {
        return -1;
    }

    if (g_job_mgr.jobs == NULL) {
        jobs_init();
    }

    if (g_job_mgr.count >= g_job_mgr.capacity) {
        job_t *new_jobs = (job_t *)realloc(g_job_mgr.jobs,
                                           g_job_mgr.capacity * 2 * sizeof(job_t));
        if (new_jobs == NULL) {
            return -1;
        }

        for (size_t i = g_job_mgr.capacity; i < g_job_mgr.capacity * 2; i++) {
            memset(&new_jobs[i], 0, sizeof(job_t));
        }

        g_job_mgr.jobs = new_jobs;
        g_job_mgr.capacity *= 2;
    }

    job_t *job = &g_job_mgr.jobs[g_job_mgr.count];
    job->job_id = g_job_mgr.next_job_id++;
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
    g_job_mgr.count++;

    return job->job_id;
}

void jobs_update_status(void) {
    if (g_job_mgr.jobs == NULL) {
        return;
    }

    for (size_t i = 0; i < g_job_mgr.count; i++) {
        job_t *job = &g_job_mgr.jobs[i];

        if (job->status == JOB_RUNNING) {
            int status = 0;
            pid_t result = waitpid(job->pid, &status, WNOHANG);

            if (result > 0 || result == -1) {
                job->status = JOB_DONE;
            }
            // 0: running
        }
    }
}

void jobs_list(void) {
    if (g_job_mgr.jobs == NULL) {
        return;
    }

    for (size_t i = 0; i < g_job_mgr.count; i++) {
        job_t *job = &g_job_mgr.jobs[i];
        const char *status_str = (job->status == JOB_RUNNING) ? "running" : "done";
        printf("[%d] %s %s\n", job->job_id, status_str, job->command_line);
    }
}

void jobs_cleanup_done(void) {
    if (g_job_mgr.jobs == NULL) {
        return;
    }

    size_t write_index = 0;

    for (size_t read_index = 0; read_index < g_job_mgr.count; read_index++) {
        job_t *job = &g_job_mgr.jobs[read_index];

        if (job->status == JOB_DONE) {
            if (job->pids != NULL) {
                free(job->pids);
            }
            if (job->command_line != NULL) {
                free(job->command_line);
            }
            memset(job, 0, sizeof(job_t));
        } else {
            if (write_index != read_index) {
                g_job_mgr.jobs[write_index] = g_job_mgr.jobs[read_index];
                memset(&g_job_mgr.jobs[read_index], 0, sizeof(job_t));
            }
            write_index++;
        }
    }

    g_job_mgr.count = write_index;
}

void jobs_cleanup_all(void) {
    if (g_job_mgr.jobs == NULL) {
        return;
    }

    for (size_t i = 0; i < g_job_mgr.count; i++) {
        job_t *job = &g_job_mgr.jobs[i];

        if (job->pids != NULL) {
            free(job->pids);
        }
        if (job->command_line != NULL) {
            free(job->command_line);
        }
    }

    free(g_job_mgr.jobs);
    memset(&g_job_mgr, 0, sizeof(job_manager_t));
}

bool jobs_has_active(void) {
    if (g_job_mgr.jobs == NULL) {
        return false;
    }

    for (size_t i = 0; i < g_job_mgr.count; i++) {
        if (g_job_mgr.jobs[i].status == JOB_RUNNING) {
            return true;
        }
    }
    return false;
}

size_t jobs_count_active(void) {
    if (g_job_mgr.jobs == NULL) {
        return 0;
    }

    size_t count = 0;
    for (size_t i = 0; i < g_job_mgr.count; i++) {
        if (g_job_mgr.jobs[i].status == JOB_RUNNING) {
            count++;
        }
    }
    return count;
}
