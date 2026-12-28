// A small in-process AU host for CI. Independently tests the built AU before
// auval checks the OS registry. This registration lives only in this process.
#include <AudioToolbox/AudioToolbox.h>
#include <CoreFoundation/CoreFoundation.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static void check(OSStatus result, const char* name) {
    if (result) {
        std::fprintf(stderr, "%s returned %d\n", name, int(result));
        std::exit(1);
    }
}
int main(int argc,char** argv) {
    if (argc!=2) return 1;
    auto path=CFURLCreateFromFileSystemRepresentation(nullptr,
        reinterpret_cast<const UInt8*>(argv[1]), std::strlen(argv[1]), true);
    auto bundle=CFBundleCreate(nullptr,path);
    if (!bundle || !CFBundleLoadExecutable(bundle)) return 2;
    auto entry=CFBundleGetFunctionPointerForName(bundle,CFSTR("P34_ZHESTAUFactory"));
    if (!entry) return 3;
    AudioComponentDescription desc{kAudioUnitType_MusicDevice,'Zhst','Ptch',0,0};
    auto comp=AudioComponentRegister(&desc,CFSTR("patch34: P34 ZHEST"),256,
        reinterpret_cast<AudioComponentFactoryFunction>(entry));
    if (!comp) return 4;
    AudioUnit au=nullptr;
    check(AudioComponentInstanceNew(comp,&au),"open");
    AudioStreamBasicDescription format{};
    format.mSampleRate=48000;
    format.mFormatID=kAudioFormatLinearPCM;
    format.mFormatFlags=kAudioFormatFlagsNativeFloatPacked | kAudioFormatFlagIsNonInterleaved;
    format.mChannelsPerFrame=2;
    format.mBitsPerChannel=32;
    format.mFramesPerPacket=1;
    format.mBytesPerPacket=format.mBytesPerFrame=sizeof(float);
    check(AudioUnitSetProperty(au,kAudioUnitProperty_StreamFormat,kAudioUnitScope_Output,0,
                              &format,sizeof(format)),"stereo format");
    check(AudioUnitInitialize(au),"initialize");
    constexpr UInt32 n=256;
    float left[n]{}, right[n]{};
    auto* buffers=static_cast<AudioBufferList*>(std::calloc(1,sizeof(AudioBufferList)+sizeof(AudioBuffer)));
    buffers->mNumberBuffers=2;
    double energy=0;
    for (int b=0;b<100;++b) {
        if (b==2) check(MusicDeviceMIDIEvent(au,0x90,69,110,0),"note on");
        if (b==42) check(MusicDeviceMIDIEvent(au,0x80,69,0,0),"note off");
        buffers->mBuffers[0]={1,sizeof(left),left};
        buffers->mBuffers[1]={1,sizeof(right),right};
        AudioTimeStamp stamp{};
        stamp.mFlags=kAudioTimeStampSampleTimeValid; stamp.mSampleTime=b*n;
        AudioUnitRenderActionFlags flags=0;
        check(AudioUnitRender(au,&flags,&stamp,0,n,buffers),"render");
        for (UInt32 i=0;i<n;++i) {
            double x=static_cast<float*>(buffers->mBuffers[0].mData)[i];
            double y=static_cast<float*>(buffers->mBuffers[1].mData)[i];
            if (!std::isfinite(x) || x!=y || std::abs(x)>.981) return 5;
            if ((b<2 || b>=96) && std::abs(x)>1e-5) return 6;
            if (b>=2 && b<42) energy+=x*x;
        }
    }
    check(AudioUnitUninitialize(au),"uninitialize");
    check(AudioComponentInstanceDispose(au),"dispose");
    std::free(buffers);
    CFRelease(bundle); CFRelease(path);
    if (energy<.1) return 7;
    std::printf("PASS AU MIDI note, stereo 48 kHz, RMS %.6f, release to silence\n",std::sqrt(energy/(40*n)));
}
