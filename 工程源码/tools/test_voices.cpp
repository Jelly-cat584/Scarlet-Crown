// Link with .build/libs.o as in build.ps1 and run from the game directory.
// This tests the installed WAVs through the same mixer without opening a device.
#include "../third_party/miniaudio.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>
#include <string>
int main() {
    std::vector<std::string> names{"moe_enable"};
    for(const auto* role:{"move","attack","mine","hit"})
        for(int i=0;i<21;++i) names.push_back("moe_"+std::string(role)+"_"+std::to_string(i));
    for(int i=0;i<10;++i) names.push_back("moe_wild_"+std::to_string(i));
    ma_engine engine{};
    auto cfg=ma_engine_config_init();
    cfg.noDevice=MA_TRUE;
    cfg.channels=2;
    cfg.sampleRate=48000;
    if(ma_engine_init(&cfg,&engine)!=MA_SUCCESS)return 1;
    float data[1024]={},loudest=0,quietest=2;
    for (const auto &name : names) {
        auto file="assets/audio/sfx/"+name+".wav";
        ma_sound s{};
        if(ma_sound_init_from_file(&engine,file.c_str(),MA_SOUND_FLAG_DECODE,nullptr,nullptr,&s)!=MA_SUCCESS) {
            std::cerr<<"Failed loading "<<file<<std::endl;
            return 2;
        }
        if(ma_sound_start(&s)!=MA_SUCCESS) return 3;
        float peak=0;
        int blocks=0;
        while(!ma_sound_at_end(&s) && blocks++<170){
            ma_uint64 n=0;
            if(ma_engine_read_pcm_frames(&engine,data,512,&n)!=MA_SUCCESS||n!=512)return 4;
            for(float value:data){if(!std::isfinite(value))return 5;peak=std::max(peak,std::abs(value));}
        }
        if(peak<.05f || peak>1.f || blocks>=170 || blocks<22){
            std::cerr<<file<<" peak="<<peak<<" blocks="<<blocks<<std::endl;
            return 6;
        }
        quietest=std::min(quietest,peak);
        loudest=std::max(loudest,peak);
        ma_sound_uninit(&s);
    }
    ma_engine_uninit(&engine);
    std::cout<<names.size()<<" Mandarin audio files decoded and mixed offline, min/max peak "<<quietest<<"/"<<loudest<<std::endl;
}
