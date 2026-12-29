#ifndef SHOTTRACKER_H
#define SHOTTRACKER_H

// Geographic coordinate
struct Coordinate {
    double latitude;
    double longitude;
};

// Possible shot tracking states
enum class ShotState {
    IDLE,
    TRACKING,
    STOPPED
};

// Shot tracking data
struct ShotTracker {
    Coordinate startPosition = {0.0, 0.0};
    double distanceYards = 0.0;
    ShotState state = ShotState::IDLE;
};

// Function declarations
void markShot(ShotTracker& tracker, Coordinate position);

void updateShot(ShotTracker& tracker, Coordinate position);

void stopShot(ShotTracker& tracker);

void clearShot(ShotTracker& tracker);

#endif