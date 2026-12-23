// SPDX-License-Identifier: MIT
// 480 x 224, RGB565. The SDK's 5 x 7 type is paired with small LCD digits.
const unsigned ink = OP1F_COLOUR(27,48,40), glass = OP1F_COLOUR(193,211,162);
const unsigned ghost = OP1F_COLOUR(169,189,145), edge = OP1F_COLOUR(104,125,94);
const unsigned shell = OP1F_COLOUR(27,31,34), ivory = OP1F_COLOUR(231,233,217);
const unsigned colors[] = {OP1F_COLOUR(107,188,249), OP1F_COLOUR(236,175,84),
                           OP1F_COLOUR(187,194,201), OP1F_COLOUR(255,103,76)};

void panel(void* c, const char* pageName, const char* title="VL-1 FIELD") {
    op1f_paint_box(c,0,0,480,224,shell);
    op1f_paint_box(c,8,7,464,210,edge);
    op1f_paint_box(c,10,10,460,204,glass);
    op1f_paint_box(c,18,17,444,24,ink);
    for (int i=0; i<3; ++i)
        op1f_paint_box(c,25+5*i,32-i*4,3,4+i*4,glass);
    op1f_paint_text(c,48,22,title,glass,2);
    op1f_paint_text(c,216,26,pageName,glass,1);
}

void lcdDigit(void* c, int x, int y, int d) {
    // a..g, with the three horizontal segments first in drawing order.
    static const unsigned char code[] = {63,6,91,79,102,109,125,7,127,111};
    static const unsigned char bars[][5] = {
        {2,0,7,2,1},{2,8,7,2,64},{2,16,7,2,8},
        {0,2,2,6,32},{9,2,2,6,2},{0,10,2,6,16},{9,10,2,6,4}
    };
    for (auto& b : bars)
        op1f_paint_box(c,x+b[0],y+b[1],b[2],b[3],(code[d]&b[4]) ? ink : ghost);
}

void scope(void* c, unsigned shape) {
    const unsigned wave = shape < 7 ? shape : shape-7;
    op1f_paint_box(c,22,95,436,62,ghost);
    for (int i=0; i<17; ++i) op1f_paint_box(c,29+26*i,125,2,4,edge);
    int last = -1;
    for (int i=0; i<128; ++i) {
        int y = pulses[(wave << 9) + ((i&63) << 3)] ? 105 : 144;
        int x = 26 + 3*i + (i>>2);
        if (i && last != y) op1f_paint_box(c,x,105,3,42,ink);
        op1f_paint_box(c,x,y,4,3,ink);
        last = y;
    }
}

// Copy the display state, never paint while holding the mask.
struct Position {
    bool enabled, held;
    Mode mode;
    unsigned count, pos, pitch;
};
Position position() {
    unsigned mask = op1f_mask();
    Position p;
    p.enabled = song.enabled && !(seqFlags & OP1F_SHOWN_OFF);
    p.held = song.held != 0;
    p.mode = song.mode;
    p.count = song.count;
    p.pos = p.mode==Playing ? song.cursor : p.mode==Recording ? p.count : song.step;
    p.pitch = p.pos ? song.notes[p.pos-1].pitch : 0;
    op1f_unmask(mask);
    return p;
}

void indicator(void* c, const Position& state) {
    bool enabled=state.enabled, held=state.held;
    Mode mode=state.mode;
    const char* label = !enabled ? "SEQ OFF" : mode==Recording ? "REC" :
                        mode==Playing ? "PLAY" : held ? "ONE KEY" : "STOP";
    if (mode == Playing) {
        for (int i=0; i<6; ++i) op1f_paint_box(c,346+2*i,22+i,2,14-2*i,glass);
    } else if (mode == Recording) {
        op1f_paint_box(c,346,25,14,8,glass);
        op1f_paint_box(c,349,22,8,14,glass);
    } else if (enabled) op1f_paint_box(c,346,23,12,12,glass);
    op1f_paint_text(c,368,22,label,glass,2);
}

void transport(void* c) {
    Position state=position();
    indicator(c,state);
    unsigned count=state.count, pos=state.pos;
    if (!state.enabled) {
        op1f_paint_text(c,255,177,"SHIFT + SEQ",ink,1);
        op1f_paint_text(c,255,190,"VL-1 ONEKEY",ink,2);
        return;
    }
    op1f_paint_text(c,255,169,count == Melody::Capacity ? "FULL" : "MEMORY",ink,1);
    for (int i=0; i<20; ++i)
        op1f_paint_box(c,255+5*i,190,4,7,unsigned(i*5)<count ? ink : ghost);
    char digits[6];
    number(digits,pos);
    op1f_paint_text(c,363,180,digits,ink,2);
    op1f_paint_text(c,406,180,"/",edge,2);
    number(digits,count);
    op1f_paint_text(c,423,180,digits,ink,2);
}

void draw(void* c, unsigned p, const int* d) {
    panel(c,pages[p]);
    transport(c);
    op1f_paint_text(c,24,51,"INSTRUMENT",ink,1);
    op1f_paint_text(c,23,65,names[d[0]],ink,3);
    scope(c,d[0]);
    op1f_paint_text(c,24,169,"ADSR CODE",ink,1);
    for (int i=0; i<8; ++i) {
        int x = 24 + 25*i + (i>=4 ? 6 : 0);
        lcdDigit(c,x,181,d[i]);
        if (p==unsigned(i>>2)) op1f_paint_box(c,x,203,11,2,ink);
    }
}

void bubble(void* c, int x, int y, int w, int h, unsigned accent) {
    op1f_paint_box(c,x+3,y+3,w,h,edge);
    op1f_paint_box(c,x,y,w,h,ink);
    op1f_paint_box(c,x+3,y+3,w-6,h-6,glass);
    op1f_paint_box(c,x+8,y+8,w-16,4,accent);
}

void drawValue(void* c, unsigned i, int d) {
    bubble(c,92,55,296,116,colors[i&3]);
    op1f_paint_text(c,106,76,labels[i],ink,2);
    if (!i && d>=0 && d<10) {
        op1f_paint_text(c,106,104,names[d],ink,4);
        char value[6]; number(value,d);
        op1f_paint_text(c,106,144,value,edge,2);
    } else {
        char value[6]; number(value,d);
        op1f_paint_text(c,106,103,value,ink,5);
        const char* unit = i==8 ? "OCT" : i==9 ? "CENT" : i==11 ? "%" : "";
        op1f_paint_text(c,240,124,unit,ink,2);
    }
}

// Hold the physical Help key to see the mapping. Normal synth/sequencer
// views contain no permanent encoder descriptions.
void drawHelp(void* c, unsigned p, bool seq) {
    bubble(c,21,44,438,158,ink);
    op1f_paint_text(c,36,64,seq ? "VL-1 ONEKEY HELP" : "ENCODER HELP",ink,2);
    if (seq) {
        static const char keys[][10] = {"REC","PLAY","STOP","LIFT/DROP"};
        static const char action[][25] = {"RECORD NEW MELODY","PLAY LOOP","STOP / RESET","PLAY NEXT NOTE"};
        for (int k=0;k<4;++k) {
            int y=89+24*k;
            op1f_paint_text(c,37,y,keys[k],ink,2);
            op1f_paint_text(c,175,y+3,action[k],ink,1);
        }
    } else {
        for (int k=0;k<4;++k) {
            int y=88+20*k;
            op1f_paint_box(c,37,y,10,10,colors[k]);
            op1f_paint_text(c,56,y,labels[4*p+k],ink,2);
        }
        op1f_paint_text(c,208,90,"RED CLICK: NEXT PAGE",ink,1);
        op1f_paint_text(c,208,108,"SHIFT+RED: PREV PAGE",ink,1);
        op1f_paint_text(c,208,126,"SHIFT+BLUE: RANDOM",ink,1);
        if (p<2) op1f_paint_text(c,208,144,"SHIFT TURN: OTHER BANK",ink,1);
    }
}

// A window of 16 attacks in recording order. No dependency on an
// engine's parameter values, pitch table, page or voice allocation.
void sequenceWindow(void* c, const Position& s) {
    unsigned first = s.pos ? (s.pos-1)&~15u : 0;
    unsigned char notes[16];
    unsigned n=0, low=127, high=0;
    for (; n<16 && first+n<s.count; ++n) {
        unsigned mask=op1f_mask();
        unsigned pitch=song.notes[first+n].pitch;
        op1f_unmask(mask);
        notes[n]=pitch;
        if (pitch<low) low=pitch;
        if (pitch>high) high=pitch;
    }
    int mid=n ? int(low+high)>>1 : 60;
    int scale=!n || high-low<=12 ? 4 : high-low<=24 ? 2 : 1;
    op1f_paint_box(c,22,100,436,99,ghost);
    for (unsigned i=0; i<16; ++i) {
        int x=28+26*i;
        bool current=first+i+1==s.pos;
        if (current) op1f_paint_box(c,x-1,104,24,91,ink);
        else if (!(i&3)) op1f_paint_box(c,x-4,105,1,87,edge);
        op1f_paint_box(c,x+8,188,5,3,current ? glass : edge);
        if (i>=n) continue;
        int offset=(int(notes[i])-mid)*scale;
        int y=146-(offset>34 ? 34 : offset< -34 ? -34 : offset);
        op1f_paint_box(c,x+2,y,18,6,current ? glass : ink);
    }
}

void drawSequencer(void* c) {
    Position s=position();
    panel(c,"SYNTH SEQUENCER","VL-1 ONEKEY");
    indicator(c,s);
    op1f_paint_text(c,24,52,"NOTE",ink,1);
    char note[6]="---";
    if (s.pos) {
        int pitch=s.pitch, octave=-1;
        while (pitch>=12) { pitch-=12; ++octave; }
        note[0]="CCDDEFFGGAAB"[pitch];
        int i=1;
        if ((0x54a>>pitch)&1) note[i++]='#';
        number(note+i,octave);
    }
    op1f_paint_text(c,24,66,note,ink,3);
    op1f_paint_text(c,245,52,s.count==Melody::Capacity ? "STEP   FULL" : "STEP   MEMORY",ink,1);
    char digits[6];
    number(digits,s.pos);
    op1f_paint_text(c,245,68,digits,ink,2);
    op1f_paint_text(c,290,68,"/",edge,2);
    number(digits,s.count);
    op1f_paint_text(c,307,68,digits,ink,2);
    sequenceWindow(c,s);
}
