// The songs: one for every road. Written as notes, played by calculated instruments.
#pragma once
#include <memory>
#include <string>
#include <vector>
struct Tune { std::vector<float> l,r; float bpm=120; std::string name,by; int len() const { return int(l.size()); } };      // 48,000 samples a second, loops without a gap
Tune compose(const std::string&road);
Tune tuneFor(const std::string&road,const std::string&cacheDir);          // the same, kept on disk after the first time
std::string songName(const std::string&road);
std::vector<std::string> radioFiles(const std::string&station,const std::string&assetsDir);
bool decodeAudioFile(const std::string&path,Tune&out);
std::vector<std::shared_ptr<Tune>> radioTunesFor(const std::string&station,const std::string&assetsDir,const std::string&cacheDir);
