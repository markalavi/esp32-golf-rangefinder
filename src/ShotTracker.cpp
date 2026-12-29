#include "ShotTracker.h"
#include "Distance.h"

// ========================================
// Mark the beginning of a shot
// ========================================

void markShot(ShotTracker& tracker, Coordinate position) {

    // Store starting coordinates
    tracker.startPosition = position;

    // Reset shot distance
    tracker.distanceYards = 0.0;

    // Begin tracking
    tracker.state = ShotState::TRACKING;
}

// ========================================
// Update the current shot distance
// ========================================

void updateShot(ShotTracker& tracker, Coordinate position) {

    // Only update distance while tracking
    if (tracker.state == ShotState::TRACKING) {

        tracker.distanceYards = calculateDistance(
            tracker.startPosition.latitude,
            tracker.startPosition.longitude,
            position.latitude,
            position.longitude
        );
    }
}

// ========================================
// Stop the current measurement
// ========================================

void stopShot(ShotTracker& tracker) {

    // Only stop an active measurement
    if (tracker.state == ShotState::TRACKING) {

        tracker.state = ShotState::STOPPED;
    }
}

// ========================================
// Reset the shot tracker
// ========================================

void clearShot(ShotTracker& tracker) {

    // Reset starting coordinates
    tracker.startPosition = {0.0, 0.0};

    // Reset distance
    tracker.distanceYards = 0.0;

    // Return to idle state
    tracker.state = ShotState::IDLE;
}