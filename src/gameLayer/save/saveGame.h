#pragma once
#include <string>
#include "run/runState.h"

bool WriteRun(const RunState &run, const std::string &path);
bool ReplaceSave(const RunState &run, const std::string &path);
bool ReadRun(RunState &run, const std::string &path);

bool HasSave();
void SaveRun(const RunState &run);
bool LoadRun(RunState &run);
void DeleteSave();
void SetSaveAside();
