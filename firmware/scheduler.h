#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "navigation.h"

#define SCOREBOARD_HEADER_SIZE 1024
#define SCOREBOARD_IMAGE_SIZE 128

typedef struct Scoreboard {
  uint32_t num_pictures;
  uint32_t reboots;
  Point    cur_location;
  uint32_t cur_time;
  char messages[3][150];
};

typedef struct ScoreboardImage {
  uint32_t timestamp;
  Point    location;
  uint16_t target_id;
};


inline Scoreboard scoreboard={0,0,{0.0,0.0},0,{"Hello\n","Welcome to\n","The Machine\n"}};

#endif