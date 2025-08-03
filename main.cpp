//Main for Testing

#include <stdio.h>
#include <unistd.h>
#include <chrono>
#include <thread>
#include <spdlog/spdlog.h>
#include <signal.h>

const std::chrono::milliseconds RETRY_DELAY{500};
// extern "C" {
//     #include "lynsyn.h"
// }

extern "C" {
    //#include "../Includes/lynsyn.h"
    #include "../../build/lynsyn-host-software/liblynsyn/lynsyn.h"
    //#include "/home/ansorosa/Desktop/CODE_REPOSITORIO/ERL_Stage_1_Framework_15_De-master-ModuloSoCLynsynTesting_GPU/build/lynsyn-host-software/liblynsyn/lynsyn.h"
}

void signalHandler(int signum) {
    spdlog::info("Caught signal {}, releasing Lynsyn resources...", signum);
    lynsyn_release();
    exit(signum);
}

bool lynsyn_startSampling(double duration, uint64_t cores) {
    // struct StartSamplingRequestPacket req;
    // req.request.cmd = USB_CMD_START_SAMPLING;
    // req.samplePeriod = lynsyn_secondsToCycles(duration);
    // req.cores = cores;
    // req.flags = SAMPLING_FLAG_PERIOD;
    // sendBytes((uint8_t*)&req, sizeof(struct StartSamplingRequestPacket));
    // samplesLeft = 0;
    // buf = sampleBuf;
    return true;
}

int main() {

    // Register signal handlers
    signal(SIGSEGV, signalHandler);
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    spdlog::set_level(spdlog::level::trace); // Enable trace logging
    // Existing initialization code

    double duration =5.0;
    uint64_t cores =4;
    printf("Attempting to initialize Lynsyn...\n");
    if (!lynsyn_init()) {
        printf("Failed to initialize Lynsyn\n");
        return 1;
    }
    printf("Lynsyn initialized\n");
    for (int i = 0; i < 3; i++) {
        printf("Starting sampling cycle %d...\n", i + 1);
        if (lynsyn_startSampling(duration, cores)) {
            printf("Sampling started\n");
            sleep(5); // Shorter duration to test

            lynsyn_release();
            lynsyn_reset();
            std::this_thread::sleep_for(RETRY_DELAY);
            
            //lynsyn_stopSampling();
            printf("Sampling stopped\n");
            sleep(1); // Wait before retry
        } else {
            printf("Failed to start sampling\n");
        }
    }
    lynsyn_release();
    printf("Lynsyn released\n");
    return 0;
}