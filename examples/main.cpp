#include <iostream>
#include <chrono>
#include <thread>
#include <random>
#include <string>
#include <vector>
#include <memory>
#include <iomanip>
#include "../include/JobScheduler.h"

// Example job functions
void simpleJob() {
    std::cout << "Executing simple job..." << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    std::cout << "Simple job completed!" << std::endl;
}

void longRunningJob() {
    std::cout << "Starting long running job..." << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(2000));
    std::cout << "Long running job completed!" << std::endl;
}

void failingJob() {
    std::cout << "Starting failing job..." << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    throw std::runtime_error("This job is designed to fail!");
}

void periodicJob() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto tm = *std::localtime(&time_t);
    
    std::cout << "Periodic job executed at " 
              << std::put_time(&tm, "%H:%M:%S") << std::endl;
}

void delayedJob() {
    std::cout << "Delayed job executed after waiting!" << std::endl;
}

void highPriorityJob() {
    std::cout << "Executing HIGH PRIORITY job!" << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    std::cout << "High priority job completed!" << std::endl;
}

void criticalJob() {
    std::cout << "Executing CRITICAL job!" << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    std::cout << "Critical job completed!" << std::endl;
}

// Job callback function
void jobCallback(JobStatus status, const std::string& message) {
    std::cout << "Job callback: Status=" << static_cast<int>(status) 
              << ", Message=" << message << std::endl;
}

// Function to demonstrate different job types
void demonstrateJobTypes(JobScheduler& scheduler) {
    std::cout << "\n=== Demonstrating Different Job Types ===" << std::endl;
    
    // Submit immediate jobs
    std::cout << "\n1. Submitting immediate jobs..." << std::endl;
    scheduler.submitJob(simpleJob, "Simple immediate job");
    scheduler.submitJob(longRunningJob, "Long running immediate job");
    
    // Submit delayed jobs
    std::cout << "\n2. Submitting delayed jobs..." << std::endl;
    scheduler.submitDelayedJob(delayedJob, std::chrono::milliseconds(1000), "Delayed job 1");
    scheduler.submitDelayedJob(delayedJob, std::chrono::milliseconds(2000), "Delayed job 2");
    
    // Submit periodic jobs
    std::cout << "\n3. Submitting periodic jobs..." << std::endl;
    scheduler.submitPeriodicJob(periodicJob, std::chrono::milliseconds(3000), "Periodic job every 3 seconds");
    
    // Submit jobs with different priorities
    std::cout << "\n4. Submitting jobs with different priorities..." << std::endl;
    scheduler.submitJob(highPriorityJob, "High priority job", JobPriority::HIGH);
    scheduler.submitJob(criticalJob, "Critical priority job", JobPriority::CRITICAL);
    
    // Submit a failing job
    std::cout << "\n5. Submitting a failing job..." << std::endl;
    scheduler.submitJob(failingJob, "Job that will fail", JobPriority::NORMAL);
}

// Function to demonstrate job management
void demonstrateJobManagement(JobScheduler& scheduler) {
    std::cout << "\n=== Demonstrating Job Management ===" << std::endl;
    
    // Submit some jobs
    std::string job1 = scheduler.submitJob(simpleJob, "Job to cancel");
    std::string job2 = scheduler.submitJob(longRunningJob, "Job to monitor");
    
    std::cout << "Submitted jobs: " << job1 << ", " << job2 << std::endl;
    
    // Wait a bit
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // Cancel one job
    std::cout << "Cancelling job: " << job1 << std::endl;
    scheduler.cancelJob(job1);
    
    // Wait for jobs to complete
    std::this_thread::sleep_for(std::chrono::milliseconds(3000));
}

// Function to demonstrate scheduler control
void demonstrateSchedulerControl(JobScheduler& scheduler) {
    std::cout << "\n=== Demonstrating Scheduler Control ===" << std::endl;
    
    // Submit some jobs
    scheduler.submitJob(simpleJob, "Job before pause");
    
    // Pause scheduler
    std::cout << "Pausing scheduler..." << std::endl;
    scheduler.pause();
    
    // Submit more jobs (these won't execute until resumed)
    scheduler.submitJob(simpleJob, "Job during pause");
    
    std::cout << "Scheduler paused. Waiting 2 seconds..." << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(2000));
    
    // Resume scheduler
    std::cout << "Resuming scheduler..." << std::endl;
    scheduler.resume();
    
    // Wait for jobs to complete
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
}

// Function to demonstrate statistics and monitoring
void demonstrateMonitoring(JobScheduler& scheduler) {
    std::cout << "\n=== Demonstrating Monitoring and Statistics ===" << std::endl;
    
    // Submit several jobs
    for (int i = 0; i < 5; ++i) {
        scheduler.submitJob(simpleJob, "Monitoring job " + std::to_string(i));
    }
    
    // Wait for some jobs to complete
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    
    // Display current status
    std::cout << "Active jobs: " << scheduler.getActiveJobCount() << std::endl;
    std::cout << "Pending jobs: " << scheduler.getPendingJobCount() << std::endl;
    std::cout << "Completed jobs: " << scheduler.getCompletedJobCount() << std::endl;
    std::cout << "Failed jobs: " << scheduler.getFailedJobCount() << std::endl;
    
    // Get and display statistics
    auto stats = scheduler.getStats();
    std::cout << "\nScheduler Statistics:" << std::endl;
    std::cout << "Total submitted: " << stats.total_jobs_submitted << std::endl;
    std::cout << "Total completed: " << stats.total_jobs_completed << std::endl;
    std::cout << "Total failed: " << stats.total_jobs_failed << std::endl;
    std::cout << "Total cancelled: " << stats.total_jobs_cancelled << std::endl;
    std::cout << "Average execution time: " << stats.average_execution_time << " ms" << std::endl;
    std::cout << "Throughput: " << stats.throughput << " jobs/sec" << std::endl;
    
    // Display all jobs
    std::cout << "\nAll Jobs:" << std::endl;
    auto all_jobs = scheduler.getAllJobs();
    for (const auto& job : all_jobs) {
        std::cout << "ID: " << job->getId() 
                  << ", Status: " << job->getStatusString()
                  << ", Priority: " << job->getPriorityString()
                  << ", Description: " << job->getDescription() << std::endl;
    }
}

// Function to demonstrate different scheduling policies
void demonstrateSchedulingPolicies(JobScheduler& scheduler) {
    std::cout << "\n=== Demonstrating Different Scheduling Policies ===" << std::endl;
    
    // Test FIFO policy
    std::cout << "\n1. FIFO Scheduling Policy:" << std::endl;
    scheduler.setSchedulingPolicy(SchedulingPolicy::FIFO);
    
    scheduler.submitJob([]() { 
        std::cout << "FIFO Job 1" << std::endl; 
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }, "FIFO Job 1");
    
    scheduler.submitJob([]() { 
        std::cout << "FIFO Job 2" << std::endl; 
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }, "FIFO Job 2");
    
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // Test Priority policy
    std::cout << "\n2. Priority Scheduling Policy:" << std::endl;
    scheduler.setSchedulingPolicy(SchedulingPolicy::PRIORITY);
    
    scheduler.submitJob([]() { 
        std::cout << "Low Priority Job" << std::endl; 
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }, "Low Priority Job", JobPriority::LOW);
    
    scheduler.submitJob([]() { 
        std::cout << "High Priority Job" << std::endl; 
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }, "High Priority Job", JobPriority::HIGH);
    
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
}

int main() {
    std::cout << "=== C++ Job Scheduler Demo ===" << std::endl;
    
    // Create scheduler with 4 worker threads
    JobScheduler scheduler(4, SchedulingPolicy::PRIORITY);
    
    try {
        // Start the scheduler
        std::cout << "Starting scheduler..." << std::endl;
        scheduler.start();
        
        // Wait a moment for scheduler to initialize
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        // Demonstrate different features
        demonstrateJobTypes(scheduler);
        demonstrateJobManagement(scheduler);
        demonstrateSchedulerControl(scheduler);
        demonstrateMonitoring(scheduler);
        demonstrateSchedulingPolicies(scheduler);
        
        // Wait for all jobs to complete
        std::cout << "\nWaiting for all jobs to complete..." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(10000));
        
        // Display final statistics
        std::cout << "\n=== Final Statistics ===" << std::endl;
        auto final_stats = scheduler.getStats();
        std::cout << "Total jobs processed: " << final_stats.total_jobs_submitted << std::endl;
        std::cout << "Successfully completed: " << final_stats.total_jobs_completed << std::endl;
        std::cout << "Failed: " << final_stats.total_jobs_failed << std::endl;
        std::cout << "Cancelled: " << final_stats.total_jobs_cancelled << std::endl;
        std::cout << "Final throughput: " << final_stats.throughput << " jobs/sec" << std::endl;
        
        // Stop the scheduler
        std::cout << "\nStopping scheduler..." << std::endl;
        scheduler.stop();
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        scheduler.shutdown();
        return 1;
    }
    
    std::cout << "\nDemo completed successfully!" << std::endl;
    return 0;
}
