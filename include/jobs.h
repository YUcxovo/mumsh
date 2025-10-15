#ifndef INCLUDE_JOBS_H_
#define INCLUDE_JOBS_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

typedef uint8_t job_status_t;
#define JOB_RUNNING ((job_status_t)0)
#define JOB_DONE ((job_status_t)1)

typedef struct job {
    int job_id;
    pid_t pid;   // Last process
    pid_t *pids; // All PIDs in pipeline
    size_t pid_count;
    char *command_line;
    job_status_t status;
} job_t;

typedef struct completed_job_record {
    int job_id;
    char *command_line;
} completed_job_record_t;

typedef struct job_history {
    completed_job_record_t *records;
    size_t count;
    size_t capacity;
} job_history_t;

typedef struct job_manager {
    job_t *jobs; // Active jobs
    size_t count;
    size_t capacity;

    job_history_t history; // Completed jobs history
    int next_job_id;
} job_manager_t;

void jobs_init(void);
int jobs_add(const pid_t *pids, size_t count, const char *cmdline);
void jobs_update_status(void);
void jobs_list(void);
void jobs_cleanup_done(void);
void jobs_cleanup_all(void);

#endif // INCLUDE_JOBS_H_
