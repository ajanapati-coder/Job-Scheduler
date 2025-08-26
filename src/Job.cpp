#include "../include/Job.h"
#include <sstream>
#include <iomanip>
#include <iostream>

Job::Job(const std::string& id, 
         JobFunction func, 
         JobPriority priority,
         JobType type)
    : id_(id)
    , func_(std::move(func))
    , priority_(priority)
    , type_(type)
    , status_(JobStatus::PENDING)
    , created_time_(std::chrono::system_clock::now())
    , scheduled_time_(std::chrono::system_clock::now())
    , start_time_(std::chrono::system_clock::time_point::min())
    , end_time_(std::chrono::system_clock::time_point::min())
    , retry_count_(0)
    , max_retries_(3)
    , timeout_(std::chrono::milliseconds(30000)) // 30 seconds default
    , period_(std::chrono::milliseconds(0))
    , description_("Job " + id)
{
}

Job::Job(Job&& other) noexcept
    : id_(std::move(other.id_))
    , description_(std::move(other.description_))
    , func_(std::move(other.func_))
    , callback_(std::move(other.callback_))
    , priority_(other.priority_)
    , type_(other.type_)
    , status_(other.status_.load())
    , created_time_(other.created_time_)
    , scheduled_time_(other.scheduled_time_)
    , start_time_(other.start_time_)
    , end_time_(other.end_time_)
    , retry_count_(other.retry_count_)
    , max_retries_(other.max_retries_)
    , timeout_(other.timeout_)
    , period_(other.period_)
    , error_message_(std::move(other.error_message_))
    , result_(std::move(other.result_))
{
    other.status_ = JobStatus::CANCELLED;
}

Job& Job::operator=(Job&& other) noexcept {
    if (this != &other) {
        id_ = std::move(other.id_);
        description_ = std::move(other.description_);
        func_ = std::move(other.func_);
        callback_ = std::move(other.callback_);
        priority_ = other.priority_;
        type_ = other.type_;
        status_ = other.status_.load();
        created_time_ = other.created_time_;
        scheduled_time_ = other.scheduled_time_;
        start_time_ = other.start_time_;
        end_time_ = other.end_time_;
        retry_count_ = other.retry_count_;
        max_retries_ = other.max_retries_;
        timeout_ = other.timeout_;
        period_ = other.period_;
        error_message_ = std::move(other.error_message_);
        result_ = std::move(other.result_);
        
        other.status_ = JobStatus::CANCELLED;
    }
    return *this;
}

void Job::execute() {
    if (status_ == JobStatus::CANCELLED) {
        return;
    }

    status_ = JobStatus::RUNNING;
    start_time_ = std::chrono::system_clock::now();
    
    try {
        if (func_) {
            func_();
            status_ = JobStatus::COMPLETED;
            result_ = "Job executed successfully";
        } else {
            status_ = JobStatus::FAILED;
            error_message_ = "No function provided";
        }
    } catch (const std::exception& e) {
        status_ = JobStatus::FAILED;
        error_message_ = e.what();
    } catch (...) {
        status_ = JobStatus::FAILED;
        error_message_ = "Unknown error occurred";
    }
    
    end_time_ = std::chrono::system_clock::now();
    
    if (callback_) {
        callback_(status_, error_message_.empty() ? result_ : error_message_);
    }
}

void Job::cancel() {
    if (status_ == JobStatus::PENDING || status_ == JobStatus::RUNNING) {
        status_ = JobStatus::CANCELLED;
        end_time_ = std::chrono::system_clock::now();
        
        if (callback_) {
            callback_(status_, "Job cancelled");
        }
    }
}

void Job::retry() {
    if (canRetry()) {
        retry_count_++;
        status_ = JobStatus::PENDING;
        start_time_ = std::chrono::system_clock::time_point::min();
        end_time_ = std::chrono::system_clock::time_point::min();
        error_message_.clear();
        result_.clear();
    }
}

bool Job::isExpired() const {
    if (timeout_.count() <= 0) {
        return false;
    }
    
    if (start_time_ == std::chrono::system_clock::time_point::min()) {
        return false;
    }
    
    auto now = std::chrono::system_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - start_time_);
    return elapsed > timeout_;
}

bool Job::canRetry() const {
    return status_ == JobStatus::FAILED && retry_count_ < max_retries_;
}

std::string Job::getStatusString() const {
    switch (status_) {
        case JobStatus::PENDING: return "PENDING";
        case JobStatus::RUNNING: return "RUNNING";
        case JobStatus::COMPLETED: return "COMPLETED";
        case JobStatus::FAILED: return "FAILED";
        case JobStatus::CANCELLED: return "CANCELLED";
        case JobStatus::TIMEOUT: return "TIMEOUT";
        default: return "UNKNOWN";
    }
}

std::string Job::getPriorityString() const {
    switch (priority_) {
        case JobPriority::LOW: return "LOW";
        case JobPriority::NORMAL: return "NORMAL";
        case JobPriority::HIGH: return "HIGH";
        case JobPriority::CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

std::string Job::getTypeString() const {
    switch (type_) {
        case JobType::IMMEDIATE: return "IMMEDIATE";
        case JobType::DELAYED: return "DELAYED";
        case JobType::PERIODIC: return "PERIODIC";
        case JobType::CRON_LIKE: return "CRON_LIKE";
        default: return "UNKNOWN";
    }
}

double Job::getExecutionTime() const {
    if (start_time_ == std::chrono::system_clock::time_point::min() ||
        end_time_ == std::chrono::system_clock::time_point::min()) {
        return 0.0;
    }
    
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time_ - start_time_);
    return duration.count() / 1000.0; // Convert to milliseconds
}
