#pragma once
// tww-vita 03.85 MODELS ON TWO CORES: what the recorder (vita_model_recorder.cpp) and Aurora's
// FIFO (command_processor.cpp, "MODEL RECORDER") share. The same declaration is in both.
struct GXVitaRecordEffect {
    const void* material; // a native list's decoded copy; null: raw bytes that may hold BP writes
    const void* live;     // the list, when it was sent as a patch
};
struct GXVitaRecord {
    unsigned char* out;
    unsigned size, capacity;
    GXVitaRecordEffect* effects;
    unsigned effectCount, effectCapacity;
    unsigned clearArrays;
};
extern "C" {
bool GXVitaRecordReady();
// Any thread, between two frame ends. False: this list needs the game thread.
bool GXVitaRecordList(GXVitaRecord* r, const void* data, unsigned size, int material);
// Game thread.
void GXVitaRecordFlush();
void GXVitaRecordSplice(const GXVitaRecord* r);
void GXVitaRecordMark(unsigned* mark2);
// 1 the same bytes since the mark (after texture loads), 0 not, -1 cannot tell (the FIFO moved)
int GXVitaRecordCompare(const GXVitaRecord* r, const unsigned* mark2, unsigned* where3);
}
