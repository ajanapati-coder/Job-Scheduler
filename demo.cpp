#include <iostream>
#include <chrono>
#include <thread>
#include <string>
#include "include/JobScheduler.h"

int main() {
    std::cout << "=== Simple Job Scheduler Demo ===" << std::endl;
    
    // Create scheduler with 2 worker threads
    JobScheduler scheduler(2, SchedulingPolicy::PRIORITY);
    
    try {
        // Start the scheduler
        std::cout << "Starting scheduler..." << std::endl;
        scheduler.start();
        
        // Wait a moment for initialization
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        // Submit some simple jobs
        std::cout << "\n1. Submitting simple jobs..." << std::endl;
        scheduler.submitJob([]() {
            std::cout << "  ✓ Simple job 1 completed" << std::endl;
        }, "Simple job 1");
        
        scheduler.submitJob([]() {
            std::cout << "  ✓ Simple job 2 completed" << std::endl;
        }, "Simple job 2");
        
        // Submit a high priority job
        std::cout << "\n2. Submitting high priority job..." << std::endl;
        scheduler.submitJob([]() {
            std::cout << "  ⚡ HIGH PRIORITY job completed!" << std::endl;
        }, "High priority job", JobPriority::HIGH);
        
        // Submit a delayed job
        std::cout << "\n3. Submitting delayed job (1 second delay)..." << std::endl;
        scheduler.submitDelayedJob([]() {
            std::cout << "  ⏰ Delayed job completed after waiting!" << std::endl;
        }, std::chrono::milliseconds(1000), "Delayed job");
        
        // Submit a periodic job (runs 3 times with 2 second intervals)
        std::cout << "\n4. Submitting periodic job (every 2 seconds, 3 times)..." << std::endl;
        int periodic_count = 0;
        auto periodic_job = std::make_shared<Job>("periodic_demo", [&periodic_count]() {
            periodic_count++;
            std::cout << "  🔄 Periodic job execution #" << periodic_count << std::endl;
            
            // Stop after 3 executions
            if (periodic_count >= 3) {
                throw std::runtime_error("Periodic job completed");
            }
        }, JobPriority::NORMAL, JobType::PERIODIC);
        
        periodic_job->setPeriod(std::chrono::milliseconds(2000));
        scheduler.submitJob(periodic_job);
        
        // Wait for all jobs to complete
        std::cout << "\n5. Waiting for jobs to complete..." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(8000));
        
        // Display final statistics
        std::cout << "\n=== Final Statistics ===" << std::endl;
        auto stats = scheduler.getStats();
        std::cout << "Total jobs submitted: " << stats.total_jobs_submitted << std::endl;
        std::cout << "Total jobs completed: " << stats.total_jobs_completed << std::endl;
        std::cout << "Total jobs failed: " << stats.total_jobs_failed << std::endl;
        std::cout << "Total jobs cancelled: " << stats.total_jobs_cancelled << std::endl;
        std::cout << "Average execution time: " << stats.average_execution_time << " ms" << std::endl;
        std::cout << "Throughput: " << stats.throughput << " jobs/sec" << std::endl;
        
        // Stop the scheduler
        std::cout << "\nStopping scheduler..." << std::endl;
        scheduler.stop();
        
        std::cout << "\n🎉 Demo completed successfully!" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        scheduler.shutdown();
        return 1;
    }
    
    return 0;
}
