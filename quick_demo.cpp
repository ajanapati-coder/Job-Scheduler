#include <iostream>
#include <chrono>
#include <thread>
#include "include/JobScheduler.h"

int main() {
    std::cout << "=== Quick 3-Second Demo ===" << std::endl;
    
    JobScheduler scheduler(2);
    scheduler.start();
    
    // Submit 3 simple jobs that complete quickly
    scheduler.submitJob([]() {
        std::cout << "  ✓ Job 1 completed" << std::endl;
    }, "Quick job 1");
    
    scheduler.submitJob([]() {
        std::cout << "  ✓ Job 2 completed" << std::endl;
    }, "Quick job 2");
    
    scheduler.submitJob([]() {
        std::cout << "  ✓ Job 3 completed" << std::endl;
    }, "Quick job 3");
    
    // Wait exactly 3 seconds
    std::cout << "Waiting 3 seconds for completion..." << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(3000));
    
    // Show results
    auto stats = scheduler.getStats();
    std::cout << "Jobs completed: " << stats.total_jobs_completed << std::endl;
    
    scheduler.stop();
    std::cout << "🎉 Demo completed in 3 seconds!" << std::endl;
    
    return 0;
}
