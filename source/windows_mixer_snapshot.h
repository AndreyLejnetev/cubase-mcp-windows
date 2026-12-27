// SPDX-License-Identifier: Apache-2.0
// Experimental exact-layout read capability; no setters or arbitrary host keys.
#pragma once
#include "windows_mixer_wire.h"
#include "windows_track_snapshot.h"

namespace CubaseMcp::Windows::Mixer::Layout {
using namespace Tracks::Layout;
inline constexpr Witness mixerWitnesses[] = {
    {0x31A4060, 0x32, "CF74812B52777E1E81019245FB228292193CFBB2AEBBA734035511A5AEA4936A"},
    {0x319ADF0, 0x8, "91ED29B082D18B62357DCF699B30FCB449BBDE5A1E5D7C02DE24AC4258667854"},
    {0x46180E0, 0x80, "80CCAA992675BFB390034F96A961E34B3C2924B1488B717A8E4DBA0E9C1E7E35"},
    {0x4618160, 0xAE, "8E94A234A4059F1183029D89DD98D7AD77399AF6AE7C15F15190469DAB404CFD"},
    {0x461CCA0, 0x56, "7E21D229D0FD359FAF46C63D3B8F0004F45C8DAFB4E3CB97AAD6E0D4BF30BE14"},
    {0x37EC530, 0xB, "1586C0C7EB58DD36154749F00ABB1117AB20FE260DCB47AF5ADDBB3C3F18013B"},
    {0x34B2510, 0x5C, "7285ECE31A1DFC8264E41FC9B71608C69288660B1630E0A8DBD1D8CD80BF495D"},
    {0x34B5C00, 0x29, "9A20C62FED95F2026C1D2B7A5AF243759EC968421D4700C895AEE2D98BE97397"},
    {0x44CDC00, 0x2B, "580F6D8D20E39B747395D261C93FAC35D3CAEB80B10AB22EF6A375304DAACFD5"},
    {0x4436F60, 0x100, "FA70E344851564C9E93152F595430AF4C7BCAA3117BDA51208B7860F0B68D612"},
    {0x4437060, 0x2C, "06AC7E53BC7A623934F45FC7B4140312F50ED9B422E2E5D5B92F00FB8275E416"},
    {0x44A3250, 0xA, "862B93DFE7E8F1019A79A78BA3247D24E4C9C17ECBC0225C22265E12E7F1D3EE"},
    {0x44CD490, 0x6, "CB7317412F65B38C998CCEB6A8A7EB00B87DEFA800EAD1B9F4AC7927A712C319"},
    {0x351AB80, 0x100, "DACA70F08B179255C6B1A2365C58A4B9FACB82E1B1BBFE8AA3BFDA253E4DF69A"},
    {0x351AC80, 0x100, "DB50CECBF58C9BAE825020FE273072EDABCFF54E78529E3F8B79845D94B3CBB4"},
    {0x351AD80, 0x100, "2A5CE6261D80BD0D1013EED59EE53AB5408A3208DB1960FD25FEE9BEE0AE6AE3"},
    {0x351AE80, 0x100, "A7CFC871B1940C89924809CEABBAB5C3D6703BD8A5333C929F4A256C3B4BBAB7"},
    {0x351AF80, 0x100, "5AC3375C0909829ACCAC97115976A13317E09E665D0EF3A8F3AE9A3E47B5EE14"},
    {0x351B080, 0x100, "DB3824197D76BDCE7E2D81AF28C59FCD25A15BF422F1239A7DD2FD43886D10C8"},
    {0x351B180, 0x100, "DE42A8D809056884C5542BA2BBB58F1B89BE4C3563FE90ED95E30AB7F00CC878"},
    {0x351B280, 0x100, "7B4573AA47E3DB5463F4E078B419DEA1994853515C26B2ACA6C116D04311682A"},
    {0x351B380, 0x100, "3706963CFFEF35B64D5C7D3DB1E7F28DC9E88F50E5216AD211F53F24E7F4C127"},
    {0x351B480, 0x100, "56BB985675FA6CAE342AEEE17A974C89BF873ECA15C891390CFFFB5E8C31C6F5"},
    {0x351B580, 0x100, "3B014FCF5F715AC35EDEC9AD882407849C42F2E848B590C55EE5C08968D7DFB7"},
    {0x351B680, 0x100, "51C9D6B55861EA148CE187FAF0327B4A5E85109D12643D2232441858F1DDB35D"},
    {0x351B780, 0x100, "5DB50C88E5D4FEE82A4F5D17AAAB1FC9EC6A29B33DC92C3AF105479B358D7554"},
    {0x351B880, 0x100, "AD8F32CE4E63B6596721ED01C8CB8503C1B9DEC5BBA3A801C8BE22D09F2EC8B8"},
    {0x351B980, 0xC1, "F040D2F2D8318A10E497674553231C9C82461081E572855C2CB757716146B2D0"},
    {0x3588C50, 0x100, "C47BAE00CE473888D7D0CA37E6250161DFB909B95B6391D084F0615E27F7DE30"},
    {0x3588D50, 0x42, "60FA117FDECC01BA8A9D98241FE26688637A0346B8A72B65CE1AF422395499DE"},
    {0x32D09E0, 0x100, "EBD125495B6E12672EDFFBD3041BF7F9CCEBA50928D30AD2A780A877F34EA6F2"},
    {0x32D0AE0, 0x100, "CF2BABA578034530BEE4208F836A934808379C70C3CC9A15C802B0D5B6FE657B"},
    {0x32D0BE0, 0x100, "130F5DA7B0BC23C0A68DD8C0B60A424B677430E0CE9CECFDF3B4421546D03ADB"},
    {0x32D0CE0, 0x26, "2566793BD9D75DCED7D80680AB37DC90E7120A3AE8A1FBC51C0C07B6B660C3A0"},
    {0x31A72A0, 0x100, "63FC0BECAFA3A50C4D672910B1C386F7A9204A61A34A6E92D1DC59F9C1A115C3"},
    {0x31A73A0, 0x2D, "1582599D60518998AFE44A89B02FFDCCFCB8DFF6F07FC354876EBC447F4E776D"},
};
inline bool readChannel (uintptr_t child, uintptr_t base, uint32_t index, const Tracks::Row& row, void* context) {
    if (!eligible(row.type)) return true;
    auto& out=static_cast<Snapshot*>(context)->values[index];
    out.state=ChannelState::Unavailable;
    const bool audio=row.type==Tracks::Type::Audio;
    if (child<0x20 || row.nameState!=Tracks::NameState::Present ||
        kind(child,base)!=row.type || !namedString(child,base,row.type)) return false;
    const auto routing=pointer(child-0x20+0x50);
    const auto rt=pointer(routing);
    const auto trackTable=audio?0x5EC60A0:0x6101C68;
    if (!table(child+0x20,trackTable,base) || !slot(base+trackTable,7,0x31A4060,base) ||
        rt!=base+(audio?0x5EC6310:0x5E63F48) || !slot(rt,28,0x319ADF0,base)) return false;
    const auto channel=pointer(routing+0xC8);
    if (!table(channel,audio?0x6195818:0x61AE460,base) ||
        !table(channel+0x48,audio?0x6195D68:0x61AE9A8,base)) return false;
    const auto controller=channel+0x40;
    const auto ct=audio?0x6195D10:0x61AE950;
    const auto lookup=audio?0x351AB80:0x3588C50;
    if (!table(controller,ct,base) || !slot(base+ct,4,lookup,base)) return false;
    const auto binding=pointer(controller+0x4A8);
    if (!table(binding,0x60FC518,base) || !slot(base+0x60FC518,4,0x31A72A0,base) ||
        !table(binding+0x48,0x64D9538,base)) return false;
    // The host may instantiate a borrowed binding wrapper; only the four
    // fixed, verified keys are allowed. Never release or edit these wrappers.
    using Lookup=uintptr_t (*) (uintptr_t,const char*);
    const auto fn=reinterpret_cast<Lookup>(base+lookup);
    constexpr const char* names[]={"volume","mute","solo","panner/PanPosCenterX"};
    for (unsigned i=0;i<4;++i) {
        const auto value=fn(controller,names[i]);
        const auto vt=pointer(value);
        if (i==0 && vt==base+0x618D240 && table(value+0x10,0x618D4D0,base) &&
            slot(vt,77,0x34B2510,base) && slot(vt,81,0x34B5C00,base) &&
            slot(base+0x618D4D0,28,0x44CDC00,base)) {
            using Gain=float (*) (uintptr_t);
            const float gain=reinterpret_cast<Gain>(base+0x34B2510)(value);
            if (std::isfinite(gain) && gain>=0 && gain<=8) { out.gain=gain; out.valid|=1; }
        } else if ((i==1 && vt==base+0x64B0BA0) || (i==2 && vt==base+0x5E874F8)) {
            uint32_t flags=0;
            if (slot(vt,28,0x44A3250,base) && read(value+0x20,&flags,sizeof flags)) {
                if (i==1) out.mute=float((flags>>8)&1u); else out.solo=float((flags>>8)&1u);
                out.valid|=1u<<i;
            }
        } else if (i==3 && vt==base+0x609B4F0 && slot(vt,70,0x44CD490,base)) {
            float v[3]{};
            if (read(value+0x50,v,sizeof v) && std::isfinite(v[0]) && std::isfinite(v[1]) &&
                std::isfinite(v[2]) && v[2]>v[1] && v[0]>=v[1] && v[0]<=v[2]) {
                const auto pan=(v[0]-v[1])/(v[2]-v[1]);
                if(std::isfinite(pan) && pan>=0 && pan<=1) { out.pan=pan; out.valid|=8; }
            }
        }
    }
    out.state=out.valid==15?ChannelState::Complete:out.valid?ChannelState::Partial:ChannelState::Unavailable;
    return out.state==ChannelState::Complete;
}
inline State capture (uintptr_t root, Snapshot& output) {
#if defined(_M_X64) && !defined(_M_ARM64EC)
    static std::atomic<bool> disabled {false};
    if(disabled.load()) return State::Fault;
    const auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    if(!base || !supportedHost() || !checkWitnesses(base) || !checkWitnessSet(base,mixerWitnesses) ||
       !rootChain(root,base)) return State::Unsupported;
    auto state=guard(root,base,&output.tracks,readChannel,&output);
    if(state==State::Fault) { disabled.store(true); output.tracks.count=0; }
    return state;
#else
    (void)root; (void)output;
    return State::Unsupported;
#endif
}
}
