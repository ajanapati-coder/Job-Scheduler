#include <iostream>
#include <chrono>
#include <thread>
#include <cassert>
#include "../include/JobScheduler.h"

void testBasicJobSubmission() {
    std::cout << "Testing basic job submission..." << std::endl;
    
    JobScheduler scheduler(2);
    scheduler.start();
    
    bool job_executed = false;
    std::string job_id = scheduler.submitJob([&job_executed]() {
        job_executed = true;
        std::cout << "Test job executed!" << std::endl;
    }, "Test job");
    
    assert(!job_id.empty());
    
    // Wait for job to complete
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    assert(job_executed);
    assert(scheduler.getCompletedJobCount() == 1);
    
    scheduler.stop();
    std::cout << "✓ Basic job submission test passed" << std::endl;
}

void testJobPriorities() {
    std::cout << "Testing job priorities..." << std::endl;
    
    JobScheduler scheduler(1, SchedulingPolicy::PRIORITY);
    scheduler.start();
    
    std::vector<int> execution_order;
    
    // Submit low priority job first
    scheduler.submitJob([&execution_order]() {
        execution_order.push_back(1);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }, "Low priority", JobPriority::LOW);
    
    // Submit high priority job second
    scheduler.submitJob([&execution_order]() {
        execution_order.push_back(2);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }, "High priority", JobPriority::HIGH);
    
    // Wait for both jobs to complete
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // High priority should execute first
    assert(execution_order.size() == 2);
    assert(execution_order[0] == 2); // High priority first
    assert(execution_order[1] == 1); // Low priority second
    
    scheduler.stop();
    std::cout << "✓ Job priorities test passed" << std::endl;
}

void testDelayedJobs() {
    std::cout << "Testing delayed jobs..." << std::endl;
    
    JobScheduler scheduler(1);
    scheduler.start();
    
    auto start_time = std::chrono::system_clock::now();
    bool job_executed = false;
    
    scheduler.submitDelayedJob([&job_executed]() {
        job_executed = true;
    }, std::chrono::milliseconds(200), "Delayed test job");
    
    // Wait less than delay
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    assert(!job_executed);
    
    // Wait for delay to complete
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    assert(job_executed);
    
    scheduler.stop();
    std::cout << "✓ Delayed jobs test passed" << std::endl;
}

void testJobCancellation() {
    std::cout << "Testing job cancellation..." << std::endl;
    
    JobScheduler scheduler(1);
    scheduler.start();
    
    bool job_cancelled = false;
    std::string job_id = scheduler.submitJob([&job_cancelled]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        job_cancelled = true;
    }, "Long running job");
    
    // Wait a bit then cancel
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    bool cancelled = scheduler.cancelJob(job_id);
    
    assert(cancelled);
    
    // Wait for cancellation to process
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    
    auto job = scheduler.getJob(job_id);
    assert(job && job->getStatus() == JobStatus::CANCELLED);
    
    scheduler.stop();
    std::cout << "✓ Job cancellation test passed" << std::endl;
}

void testSchedulerControl() {
    std::cout << "Testing scheduler control..." << std::endl;
    
    JobScheduler scheduler(1);
    scheduler.start();
    
    bool job_executed = false;
    
    // Submit job
    scheduler.submitJob([&job_executed]() {
        job_executed = true;
    }, "Control test job");
    
    // Pause scheduler
    scheduler.pause();
    assert(scheduler.isPaused());
    
    // Wait a bit
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    
    // Resume scheduler
    scheduler.resume();
    assert(!scheduler.isPaused());
    
    // Wait for job to complete
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    assert(job_executed);
    
    scheduler.stop();
    std::cout << "✓ Scheduler control test passed" << std::endl;
}

int main() {
    std::cout << "=== Job Scheduler Test Suite ===" << std::endl;
    
    try {
        testBasicJobSubmission();
        testJobPriorities();
        testDelayedJobs();
        testJobCancellation();
        testSchedulerControl();
        
        std::cout << "\n🎉 All tests passed successfully!" << std::endl;
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "❌ Test failed with unknown error" << std::endl;
        return 1;
    }
}
