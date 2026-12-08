#include "../src/main/jni/System/Hooks/NativeValidation.h"
#include <array>
#include <cassert>
#include <cstring>
#include <limits>
#include <cstdio>

int main() {
    using namespace native_validation;
    std::array<unsigned char, 512> bytes{};
    constexpr unsigned char note[]{4,0,0,0,8,0,0,0,3,0,0,0,'G','N','U',0,
        0x05,0x6d,0x63,0x90,0xcc,0x71,0x28,0x65};
    std::memcpy(bytes.data()+0x20,note,sizeof(note));
    std::array<ElfW(Phdr),3> segments{};
    segments[0].p_type=PT_LOAD;segments[0].p_flags=PF_R;segments[0].p_memsz=0x80;
    segments[1].p_type=PT_LOAD;segments[1].p_flags=PF_R|PF_X;segments[1].p_vaddr=0x80;segments[1].p_memsz=0x100;
    segments[2].p_type=PT_NOTE;segments[2].p_vaddr=0x20;segments[2].p_filesz=sizeof(note);
    const CodeCheck check{"Method changed",0x90,{1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16}};
    std::memcpy(bytes.data()+check.rva,check.expected.data(),check.expected.size());
    const auto base=reinterpret_cast<std::uintptr_t>(bytes.data());
    const char* reason=nullptr;
    const auto validate=[&] {return ValidateModule(base,segments.data(),segments.size(),&check,1,reason);};
    assert(MatchesBuildIdNote(note,sizeof(note))&&!MatchesBuildIdNote(note,sizeof(note)-1));
    assert(!MatchesBuildIdNote(nullptr,sizeof(note)));
    assert(validate()==ValidationResult::Ready&&reason==nullptr);
    bytes[check.rva]^=1;assert(validate()==ValidationResult::InvalidProfile&&reason==check.failure);bytes[check.rva]^=1;
    bytes[0x30]^=1;assert(validate()==ValidationResult::InvalidProfile);bytes[0x30]^=1;
    for(unsigned flags:{unsigned(PF_R),unsigned(PF_X),0u}) {
        segments[1].p_flags=flags;assert(validate()==ValidationResult::InvalidProfile);
    }
    segments[1].p_flags=PF_R|PF_X;
    segments[1].p_memsz=0x18;assert(validate()==ValidationResult::InvalidProfile);segments[1].p_memsz=0x100;
    segments[0].p_flags=0;assert(validate()==ValidationResult::InvalidProfile);segments[0].p_flags=PF_R;
    segments[2].p_filesz=23;assert(validate()==ValidationResult::InvalidProfile);segments[2].p_filesz=sizeof(note);
    auto overflow=check;overflow.rva=std::numeric_limits<std::uintptr_t>::max();
    assert(ValidateModule(base,segments.data(),segments.size(),&overflow,1,reason)==ValidationResult::InvalidProfile);
    assert(ValidateModule(std::numeric_limits<std::uintptr_t>::max()-8,segments.data(),segments.size(),&check,1,reason)==ValidationResult::InvalidProfile);
    assert(ValidateModule(0,segments.data(),segments.size(),&check,1,reason)==ValidationResult::InvalidProfile);
    assert(!ValidateEntrypoints(base,&check,1,reason));
    std::puts("Shared native validation: build identity, unchanged method anchors, segment permissions, truncation and overflow guards passed");
}
