#include "../include/JobScheduler.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <random>

JobScheduler::JobScheduler(size_t thread_pool_size, SchedulingPolicy policy)
    : running_(false)
    , paused_(false)
    , shutdown_requested_(false)
    , scheduling_policy_(policy)
    , thread_pool_size_(thread_pool_size)
    , max_queue_size_(1000)
    , default_job_timeout_(std::chrono::milliseconds(30000))
{
    stats_.start_time = std::chrono::system_clock::now();
    stats_.last_job_time = stats_.start_time;
}

JobScheduler::~JobScheduler() {
    shutdown();
}

JobScheduler::JobScheduler(JobScheduler&& other) noexcept
    : running_(other.running_.load())
    , paused_(other.paused_.load())
    , shutdown_requested_(other.shutdown_requested_.load())
    , scheduling_policy_(other.scheduling_policy_)
    , thread_pool_size_(other.thread_pool_size_)
    , max_queue_size_(other.max_queue_size_)
    , default_job_timeout_(other.default_job_timeout_)
    , worker_threads_(std::move(other.worker_threads_))
    , job_queue_(std::move(other.job_queue_))
    , active_jobs_(std::move(other.active_jobs_))
    , completed_jobs_(std::move(other.completed_jobs_))
    , stats_(other.stats_)
{
    other.running_ = false;
    other.paused_ = false;
    other.shutdown_requested_ = true;
}

JobScheduler& JobScheduler::operator=(JobScheduler&& other) noexcept {
    if (this != &other) {
        shutdown();
        
        running_ = other.running_.load();
        paused_ = other.paused_.load();
        shutdown_requested_ = other.shutdown_requested_.load();
        scheduling_policy_ = other.scheduling_policy_;
        thread_pool_size_ = other.thread_pool_size_;
        max_queue_size_ = other.max_queue_size_;
        default_job_timeout_ = other.default_job_timeout_;
        worker_threads_ = std::move(other.worker_threads_);
        job_queue_ = std::move(other.job_queue_);
        active_jobs_ = std::move(other.active_jobs_);
        completed_jobs_ = std::move(other.completed_jobs_);
        stats_ = other.stats_;
        
        other.running_ = false;
        other.paused_ = false;
        other.shutdown_requested_ = true;
    }
    return *this;
}

std::string JobScheduler::submitJob(std::shared_ptr<Job> job) {
    if (!job) {
        return "";
    }
    
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    
    if (job_queue_.size() >= max_queue_size_) {
        throw std::runtime_error("Job queue is full");
    }
    
    std::string job_id = job->getId();
    if (job_id.empty()) {
        job_id = generateJobId();
        // Note: In a real implementation, you'd need to modify the Job class to allow ID changes
    }
    
    addJobToQueue(job);
    active_jobs_[job_id] = job;
    
    updateStats(job);
    logJobEvent(job_id, "Submitted");
    
    job_available_.notify_one();
    
    return job_id;
}

std::string JobScheduler::submitJob(Job::JobFunction func, 
                                   const std::string& description,
                                   JobPriority priority,
                                   JobType type) {
    auto job = std::make_shared<Job>(generateJobId(), std::move(func), priority, type);
    job->setDescription(description);
    job->setTimeout(default_job_timeout_);
    
    return submitJob(job);
}

std::string JobScheduler::submitDelayedJob(Job::JobFunction func,
                                          std::chrono::milliseconds delay,
                                          const std::string& description,
                                          JobPriority priority) {
    auto job = std::make_shared<Job>(generateJobId(), std::move(func), priority, JobType::DELAYED);
    job->setDescription(description);
    job->setTimeout(default_job_timeout_);
    
    auto scheduled_time = std::chrono::system_clock::now() + delay;
    job->setScheduledTime(scheduled_time);
    
    return submitJob(job);
}

std::string JobScheduler::submitPeriodicJob(Job::JobFunction func,
                                           std::chrono::milliseconds period,
                                           const std::string& description,
                                           JobPriority priority) {
    auto job = std::make_shared<Job>(generateJobId(), std::move(func), priority, JobType::PERIODIC);
    job->setDescription(description);
    job->setTimeout(default_job_timeout_);
    job->setPeriod(period);
    
    return submitJob(job);
}

bool JobScheduler::cancelJob(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    
    auto it = active_jobs_.find(job_id);
    if (it != active_jobs_.end()) {
        it->second->cancel();
        logJobEvent(job_id, "Cancelled");
        return true;
    }
    
    return false;
}

bool JobScheduler::pauseJob(const std::string& job_id) {
    // Implementation would depend on how you want to handle paused jobs
    // For now, we'll just return false as this is a placeholder
    return false;
}

bool JobScheduler::resumeJob(const std::string& job_id) {
    // Implementation would depend on how you want to handle paused jobs
    // For now, we'll just return false as this is a placeholder
    return false;
}

bool JobScheduler::retryJob(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    
    auto it = active_jobs_.find(job_id);
    if (it != active_jobs_.end() && it->second->canRetry()) {
        it->second->retry();
        addJobToQueue(it->second);
        logJobEvent(job_id, "Retrying");
        return true;
    }
    
    return false;
}

void JobScheduler::start() {
    if (running_.load()) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    running_ = true;
    paused_ = false;
    shutdown_requested_ = false;
    
    createWorkerThreads();
    logJobEvent("", "Scheduler started");
}

void JobScheduler::stop() {
    if (!running_.load()) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    running_ = false;
    job_available_.notify_all();
    
    joinWorkerThreads();
    logJobEvent("", "Scheduler stopped");
}

void JobScheduler::pause() {
    paused_ = true;
    logJobEvent("", "Scheduler paused");
}

void JobScheduler::resume() {
    paused_ = false;
    job_available_.notify_all();
    logJobEvent("", "Scheduler resumed");
}

void JobScheduler::shutdown() {
    if (shutdown_requested_.load()) {
        return;
    }
    
    shutdown_requested_ = true;
    running_ = false;
    paused_ = false;
    
    job_available_.notify_all();
    scheduler_condition_.notify_all();
    
    joinWorkerThreads();
    
    // Clear all jobs
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    while (!job_queue_.empty()) {
        job_queue_.pop();
    }
    active_jobs_.clear();
    completed_jobs_.clear();
    
    logJobEvent("", "Scheduler shutdown");
}

size_t JobScheduler::getActiveJobCount() const {
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    return active_jobs_.size();
}

size_t JobScheduler::getPendingJobCount() const {
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    return job_queue_.size();
}

size_t JobScheduler::getCompletedJobCount() const {
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    return completed_jobs_.size();
}

size_t JobScheduler::getFailedJobCount() const {
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    size_t count = 0;
    for (const auto& pair : completed_jobs_) {
        if (pair.second->getStatus() == JobStatus::FAILED) {
            count++;
        }
    }
    return count;
}

std::shared_ptr<Job> JobScheduler::getJob(const std::string& job_id) const {
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    
    auto it = active_jobs_.find(job_id);
    if (it != active_jobs_.end()) {
        return it->second;
    }
    
    auto completed_it = completed_jobs_.find(job_id);
    if (completed_it != completed_jobs_.end()) {
        return completed_it->second;
    }
    
    return nullptr;
}

std::vector<std::shared_ptr<Job>> JobScheduler::getAllJobs() const {
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    
    std::vector<std::shared_ptr<Job>> all_jobs;
    all_jobs.reserve(active_jobs_.size() + completed_jobs_.size());
    
    for (const auto& pair : active_jobs_) {
        all_jobs.push_back(pair.second);
    }
    
    for (const auto& pair : completed_jobs_) {
        all_jobs.push_back(pair.second);
    }
    
    return all_jobs;
}

std::vector<std::shared_ptr<Job>> JobScheduler::getJobsByStatus(JobStatus status) const {
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    
    std::vector<std::shared_ptr<Job>> jobs;
    
    for (const auto& pair : active_jobs_) {
        if (pair.second->getStatus() == status) {
            jobs.push_back(pair.second);
        }
    }
    
    for (const auto& pair : completed_jobs_) {
        if (pair.second->getStatus() == status) {
            jobs.push_back(pair.second);
        }
    }
    
    return jobs;
}

std::vector<std::shared_ptr<Job>> JobScheduler::getJobsByPriority(JobPriority priority) const {
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    
    std::vector<std::shared_ptr<Job>> jobs;
    
    for (const auto& pair : active_jobs_) {
        if (pair.second->getPriority() == priority) {
            jobs.push_back(pair.second);
        }
    }
    
    for (const auto& pair : completed_jobs_) {
        if (pair.second->getPriority() == priority) {
            jobs.push_back(pair.second);
        }
    }
    
    return jobs;
}

void JobScheduler::setSchedulingPolicy(SchedulingPolicy policy) {
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    scheduling_policy_ = policy;
}

void JobScheduler::setThreadPoolSize(size_t size) {
    if (size == 0) {
        size = std::thread::hardware_concurrency();
    }
    
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    thread_pool_size_ = size;
    
    if (running_.load()) {
        // Restart worker threads with new size
        joinWorkerThreads();
        createWorkerThreads();
    }
}

void JobScheduler::setMaxQueueSize(size_t size) {
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    max_queue_size_ = size;
}

void JobScheduler::setJobTimeout(std::chrono::milliseconds timeout) {
    default_job_timeout_ = timeout;
}

JobScheduler::SchedulerStats JobScheduler::getStats() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return stats_;
}

void JobScheduler::resetStats() {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    stats_ = SchedulerStats{};
    stats_.start_time = std::chrono::system_clock::now();
    stats_.last_job_time = stats_.start_time;
}

void JobScheduler::workerThreadFunction() {
    while (running_.load() && !shutdown_requested_.load()) {
        std::shared_ptr<Job> job = nullptr;
        
        {
            std::unique_lock<std::mutex> lock(scheduler_mutex_);
            job_available_.wait(lock, [this] {
                return !running_.load() || 
                       shutdown_requested_.load() || 
                       !job_queue_.empty();
            });
            
            if (!running_.load() || shutdown_requested_.load()) {
                break;
            }
            
            if (!job_queue_.empty()) {
                job = getNextJob();
            }
        }
        
        if (job && !paused_.load()) {
            processJob(job);
        }
    }
}

void JobScheduler::scheduleJob(std::shared_ptr<Job> job) {
    if (!job) {
        return;
    }
    
    addJobToQueue(job);
    job_available_.notify_one();
}

void JobScheduler::processJob(std::shared_ptr<Job> job) {
    if (!job) {
        return;
    }
    
    try {
        job->execute();
        
        // Move job to completed jobs
        {
            std::lock_guard<std::mutex> lock(scheduler_mutex_);
            auto it = active_jobs_.find(job->getId());
            if (it != active_jobs_.end()) {
                active_jobs_.erase(it);
                completed_jobs_[job->getId()] = job;
            }
        }
        
        // Handle periodic jobs
        if (job->getType() == JobType::PERIODIC && job->getStatus() == JobStatus::COMPLETED) {
            reschedulePeriodicJob(job);
        }
        
        updateStats(job);
        logJobEvent(job->getId(), "Completed");
        
    } catch (const std::exception& e) {
        job->cancel();
        logJobEvent(job->getId(), "Exception: " + std::string(e.what()));
    }
}

void JobScheduler::cleanupCompletedJobs() {
    std::lock_guard<std::mutex> lock(scheduler_mutex_);
    
    auto it = completed_jobs_.begin();
    while (it != completed_jobs_.end()) {
        if (it->second->getStatus() == JobStatus::COMPLETED ||
            it->second->getStatus() == JobStatus::FAILED ||
            it->second->getStatus() == JobStatus::CANCELLED) {
            it = completed_jobs_.erase(it);
        } else {
            ++it;
        }
    }
}

void JobScheduler::updateStats(const std::shared_ptr<Job>& job) {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    
    stats_.total_jobs_submitted++;
    stats_.last_job_time = std::chrono::system_clock::now();
    
    if (job->getStatus() == JobStatus::COMPLETED) {
        stats_.total_jobs_completed++;
        stats_.average_execution_time = 
            (stats_.average_execution_time * (stats_.total_jobs_completed - 1) + 
             job->getExecutionTime()) / stats_.total_jobs_completed;
    } else if (job->getStatus() == JobStatus::FAILED) {
        stats_.total_jobs_failed++;
    } else if (job->getStatus() == JobStatus::CANCELLED) {
        stats_.total_jobs_cancelled++;
    }
    
    // Calculate throughput
    auto now = std::chrono::system_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(now - stats_.start_time);
    if (duration.count() > 0) {
        stats_.throughput = static_cast<double>(stats_.total_jobs_completed) / duration.count();
    }
}

void JobScheduler::addJobToQueue(std::shared_ptr<Job> job) {
    JobQueueItem item{job, job->getScheduledTime()};
    job_queue_.push(item);
}

std::shared_ptr<Job> JobScheduler::getNextJob() {
    if (job_queue_.empty()) {
        return nullptr;
    }
    
    auto item = job_queue_.top();
    job_queue_.pop();
    return item.job;
}

bool JobScheduler::shouldProcessJob(const std::shared_ptr<Job>& job) const {
    if (!job) {
        return false;
    }
    
    auto now = std::chrono::system_clock::now();
    return job->getScheduledTime() <= now;
}

std::string JobScheduler::generateJobId() const {
    static std::atomic<int> counter{0};
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(1000, 9999);
    
    std::ostringstream oss;
    oss << "job_" << std::setfill('0') << std::setw(4) << counter.fetch_add(1) 
        << "_" << dis(gen);
    return oss.str();
}

void JobScheduler::logJobEvent(const std::string& job_id, const std::string& event) const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto tm = *std::localtime(&time_t);
    
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S") << " ";
    
    if (!job_id.empty()) {
        oss << "[" << job_id << "] ";
    }
    
    oss << event << std::endl;
    
    std::cout << oss.str();
}

void JobScheduler::handleJobTimeout(std::shared_ptr<Job> job) {
    if (job && job->isExpired()) {
        job->cancel();
        logJobEvent(job->getId(), "Timeout");
    }
}

void JobScheduler::schedulePeriodicJob(std::shared_ptr<Job> job) {
    if (job->getType() == JobType::PERIODIC) {
        auto next_time = std::chrono::system_clock::now() + job->getPeriod();
        job->setScheduledTime(next_time);
        addJobToQueue(job);
    }
}

void JobScheduler::reschedulePeriodicJob(std::shared_ptr<Job> job) {
    if (job->getType() == JobType::PERIODIC && job->getPeriod().count() > 0) {
        auto next_time = std::chrono::system_clock::now() + job->getPeriod();
        job->setScheduledTime(next_time);
        job->setStatus(JobStatus::PENDING);
        addJobToQueue(job);
        active_jobs_[job->getId()] = job;
    }
}

void JobScheduler::createWorkerThreads() {
    for (size_t i = 0; i < thread_pool_size_; ++i) {
        worker_threads_.emplace_back(&JobScheduler::workerThreadFunction, this);
    }
}

void JobScheduler::joinWorkerThreads() {
    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    worker_threads_.clear();
}

void JobScheduler::stopWorkerThreads() {
    // Worker threads will naturally stop when running_ becomes false
    // This method is a placeholder for more complex thread management if needed
}
