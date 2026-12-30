#pragma once
#include "mslug2/recomp/stage_data.h"
#include "mslug2/recomp/motion.h"
#include "mslug2/recomp/frame_runner.h"
#include "mslug2/recomp/rom_identity.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <span>
#include <string>
#include <vector>

using namespace mslug2::recomp;


int stage_failure(const char* file, int line);
