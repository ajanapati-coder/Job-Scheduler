#ifndef JOB_SCHEDULER_H
#define JOB_SCHEDULER_H

#include "Job.h"
#include <queue>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <memory>
#include <unordered_map>
#include <chrono>
#include <functional>

enum class SchedulingPolicy {
    FIFO,           // First In, First Out
    PRIORITY,       // Priority-based scheduling
    ROUND_ROBIN,    // Round-robin scheduling
    SHORTEST_JOB,   // Shortest job first
    LONGEST_JOB     // Longest job first
};

class JobScheduler {
public:
    // Constructor and destructor
    explicit JobScheduler(size_t thread_pool_size = std::thread::hardware_concurrency(),
                         SchedulingPolicy policy = SchedulingPolicy::PRIORITY);
    ~JobScheduler();

    // Copy constructor and assignment
    JobScheduler(const JobScheduler& other) = delete;
    JobScheduler& operator=(const JobScheduler& other) = delete;

    // Move constructor and assignment
    JobScheduler(JobScheduler&& other) noexcept;
    JobScheduler& operator=(JobScheduler&& other) noexcept;

    // Job submission methods
    std::string submitJob(std::shared_ptr<Job> job);
    std::string submitJob(Job::JobFunction func, 
                         const std::string& description = "",
                         JobPriority priority = JobPriority::NORMAL,
                         JobType type = JobType::IMMEDIATE);
    
    std::string submitDelayedJob(Job::JobFunction func,
                                std::chrono::milliseconds delay,
                                const std::string& description = "",
                                JobPriority priority = JobPriority::NORMAL);
    
    std::string submitPeriodicJob(Job::JobFunction func,
                                 std::chrono::milliseconds period,
                                 const std::string& description = "",
                                 JobPriority priority = JobPriority::NORMAL);

    // Job management
    bool cancelJob(const std::string& job_id);
    bool pauseJob(const std::string& job_id);
    bool resumeJob(const std::string& job_id);
    bool retryJob(const std::string& job_id);
    
    // Scheduler control
    void start();
    void stop();
    void pause();
    void resume();
    void shutdown();
    
    // Status and monitoring
    bool isRunning() const { return running_.load(); }
    bool isPaused() const { return paused_.load(); }
    size_t getActiveJobCount() const;
    size_t getPendingJobCount() const;
    size_t getCompletedJobCount() const;
    size_t getFailedJobCount() const;
    
    // Job information
    std::shared_ptr<Job> getJob(const std::string& job_id) const;
    std::vector<std::shared_ptr<Job>> getAllJobs() const;
    std::vector<std::shared_ptr<Job>> getJobsByStatus(JobStatus status) const;
    std::vector<std::shared_ptr<Job>> getJobsByPriority(JobPriority priority) const;
    
    // Configuration
    void setSchedulingPolicy(SchedulingPolicy policy);
    void setThreadPoolSize(size_t size);
    void setMaxQueueSize(size_t size);
    void setJobTimeout(std::chrono::milliseconds timeout);
    
    // Statistics
    struct SchedulerStats {
        size_t total_jobs_submitted = 0;
        size_t total_jobs_completed = 0;
        size_t total_jobs_failed = 0;
        size_t total_jobs_cancelled = 0;
        double average_execution_time = 0.0;
        double throughput = 0.0; // jobs per second
        std::chrono::system_clock::time_point start_time;
        std::chrono::system_clock::time_point last_job_time;
    };
    
    SchedulerStats getStats() const;
    void resetStats();

private:
    // Internal types
    struct JobQueueItem {
        std::shared_ptr<Job> job;
        std::chrono::system_clock::time_point scheduled_time;
        
        bool operator>(const JobQueueItem& other) const {
            return scheduled_time > other.scheduled_time;
        }
    };
    
    // Member variables
    mutable std::mutex scheduler_mutex_;
    mutable std::mutex stats_mutex_;
    
    std::atomic<bool> running_;
    std::atomic<bool> paused_;
    std::atomic<bool> shutdown_requested_;
    
    SchedulingPolicy scheduling_policy_;
    size_t thread_pool_size_;
    size_t max_queue_size_;
    std::chrono::milliseconds default_job_timeout_;
    
    std::vector<std::thread> worker_threads_;
    std::priority_queue<JobQueueItem, std::vector<JobQueueItem>, std::greater<JobQueueItem>> job_queue_;
    std::unordered_map<std::string, std::shared_ptr<Job>> active_jobs_;
    std::unordered_map<std::string, std::shared_ptr<Job>> completed_jobs_;
    
    std::condition_variable job_available_;
    std::condition_variable scheduler_condition_;
    
    SchedulerStats stats_;
    
    // Internal methods
    void workerThreadFunction();
    void scheduleJob(std::shared_ptr<Job> job);
    void processJob(std::shared_ptr<Job> job);
    void cleanupCompletedJobs();
    void updateStats(const std::shared_ptr<Job>& job);
    
    // Job queue management
    void addJobToQueue(std::shared_ptr<Job> job);
    std::shared_ptr<Job> getNextJob();
    bool shouldProcessJob(const std::shared_ptr<Job>& job) const;
    
    // Utility methods
    std::string generateJobId() const;
    void logJobEvent(const std::string& job_id, const std::string& event) const;
    void handleJobTimeout(std::shared_ptr<Job> job);
    
    // Periodic job management
    void schedulePeriodicJob(std::shared_ptr<Job> job);
    void reschedulePeriodicJob(std::shared_ptr<Job> job);
    
    // Thread management
    void createWorkerThreads();
    void joinWorkerThreads();
    void stopWorkerThreads();
};

#endif // JOB_SCHEDULER_H
