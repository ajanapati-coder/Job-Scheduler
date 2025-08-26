#ifndef JOB_H
#define JOB_H

#include <string>
#include <functional>
#include <chrono>
#include <memory>
#include <atomic>

enum class JobPriority {
    LOW = 0,
    NORMAL = 1,
    HIGH = 2,
    CRITICAL = 3
};

enum class JobStatus {
    PENDING,
    RUNNING,
    COMPLETED,
    FAILED,
    CANCELLED,
    TIMEOUT
};

enum class JobType {
    IMMEDIATE,      // Run immediately
    DELAYED,        // Run after a delay
    PERIODIC,       // Run at regular intervals
    CRON_LIKE      // Run based on cron-like schedule
};

class Job {
public:
    using JobFunction = std::function<void()>;
    using JobCallback = std::function<void(JobStatus, const std::string&)>;

    // Constructor
    Job(const std::string& id, 
        JobFunction func, 
        JobPriority priority = JobPriority::NORMAL,
        JobType type = JobType::IMMEDIATE);

    // Destructor
    ~Job() = default;

    // Copy constructor and assignment
    Job(const Job& other) = delete;
    Job& operator=(const Job& other) = delete;

    // Move constructor and assignment
    Job(Job&& other) noexcept;
    Job& operator=(Job&& other) noexcept;

    // Getters
    const std::string& getId() const { return id_; }
    JobPriority getPriority() const { return priority_; }
    JobType getType() const { return type_; }
    JobStatus getStatus() const { return status_; }
    const std::string& getDescription() const { return description_; }
    std::chrono::system_clock::time_point getCreatedTime() const { return created_time_; }
    std::chrono::system_clock::time_point getScheduledTime() const { return scheduled_time_; }
    std::chrono::system_clock::time_point getStartTime() const { return start_time_; }
    std::chrono::system_clock::time_point getEndTime() const { return end_time_; }
    int getRetryCount() const { return retry_count_; }
    int getMaxRetries() const { return max_retries_; }
    std::chrono::milliseconds getTimeout() const { return timeout_; }
    std::chrono::milliseconds getPeriod() const { return period_; }

    // Setters
    void setDescription(const std::string& description) { description_ = description; }
    void setPriority(JobPriority priority) { priority_ = priority; }
    void setMaxRetries(int max_retries) { max_retries_ = max_retries; }
    void setTimeout(std::chrono::milliseconds timeout) { timeout_ = timeout; }
    void setPeriod(std::chrono::milliseconds period) { period_ = period; }
    void setScheduledTime(std::chrono::system_clock::time_point time) { scheduled_time_ = time; }
    void setCallback(JobCallback callback) { callback_ = callback; }
    void setStatus(JobStatus status) { status_ = status; }

    // Job execution
    void execute();
    void cancel();
    void retry();
    bool isExpired() const;
    bool canRetry() const;

    // Utility methods
    std::string getStatusString() const;
    std::string getPriorityString() const;
    std::string getTypeString() const;
    double getExecutionTime() const; // in milliseconds

private:
    std::string id_;
    std::string description_;
    JobFunction func_;
    JobCallback callback_;
    
    JobPriority priority_;
    JobType type_;
    std::atomic<JobStatus> status_;
    
    std::chrono::system_clock::time_point created_time_;
    std::chrono::system_clock::time_point scheduled_time_;
    std::chrono::system_clock::time_point start_time_;
    std::chrono::system_clock::time_point end_time_;
    
    int retry_count_;
    int max_retries_;
    std::chrono::milliseconds timeout_;
    std::chrono::milliseconds period_;
    
    std::string error_message_;
    std::string result_;
};

#endif // JOB_H
