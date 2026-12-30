#pragma once
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

// Keep the original key/value format. A footer detects a truncated v1 file.
struct Save {
    std::string file;
    std::map<std::string,float> n;
    std::map<std::string,std::string> s;
    float get(const std::string& k,float d=0) const {
        auto i=n.find(k);
        return i==n.end()?d:i->second;
    }
    void load(const std::string& path){
        file=path; futureVersion=false;
        n.clear(); s.clear();
        validPrimary=read(path);
        if(!validPrimary && !futureVersion) read(path+".bak");
    }
    bool store(){
        if(file.empty() || futureVersion) return false;
        const auto tmp=file+".tmp", backup=file+".bak";
        std::ofstream out(tmp);
        out.precision(9);
        out<<"#underground 1\n";
        for(auto& k:n) out<<k.first<<" "<<k.second<<"\n";
        for(auto& k:s) out<<"$"<<k.first<<" "<<k.second<<"\n";
        out<<"#end\n";
        out.close();
        if(!out) return false;
        if(validPrimary){
            std::error_code ec;
            std::filesystem::copy_file(file,backup+".tmp",std::filesystem::copy_options::overwrite_existing,ec);
            if(ec || std::rename((backup+".tmp").c_str(),backup.c_str())) return false;
        }
        if(std::rename(tmp.c_str(),file.c_str())) return false;
        validPrimary=true;
        return true;
    }
private:
    bool validPrimary=false, futureVersion=false;
    bool read(const std::string& path){
        std::ifstream in(path);
        decltype(n) numbers;
        decltype(s) strings;
        bool versioned=false, complete=false;
        std::string line;
        while(std::getline(in,line)){
            if(!line.empty()&&line.back()=='\r') line.pop_back();
            if(line.empty()) continue;
            if(complete) return false;
            if(line.rfind("#underground ",0)==0){
                if(line!="#underground 1"){ futureVersion=true; return false; }
                versioned=true;
                continue;
            }
            if(line=="#end"){ complete=true; continue; }
            const auto p=line.find(' ');
            if(p==std::string::npos || !p) return false;
            if(line[0]=='$') strings[line.substr(1,p-1)]=line.substr(p+1);
            else {
                std::istringstream value(line.substr(p+1));
                float x;
                if(!(value>>x) || !std::isfinite(x) || !value.eof()) return false;
                numbers[line.substr(0,p)]=x;
            }
        }
        if(in.bad() || (versioned&&!complete) || (numbers.empty()&&strings.empty())) return false;
        n.swap(numbers); s.swap(strings);
        return true;
    }
};
