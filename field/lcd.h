// SPDX-License-Identifier: MIT
// 480 x 224, RGB565. The SDK's 5 x 7 type is paired with small LCD digits.
const unsigned ink = OP1F_COLOUR(27,48,40), glass = OP1F_COLOUR(193,211,162);
const unsigned ghost = OP1F_COLOUR(169,189,145), edge = OP1F_COLOUR(104,125,94);
const unsigned shell = OP1F_COLOUR(27,31,34), ivory = OP1F_COLOUR(231,233,217);
const unsigned colors[] = {OP1F_COLOUR(107,188,249), OP1F_COLOUR(236,175,84),
                           OP1F_COLOUR(187,194,201), OP1F_COLOUR(255,103,76)};

void panel(void* c, const char* pageName, const char* title="DZ VL1 FIELD") {
    op1f_paint_box(c,0,0,480,224,shell);
    op1f_paint_box(c,8,7,464,132,edge);
    op1f_paint_box(c,10,10,460,129,glass);
    op1f_paint_box(c,18,17,444,24,ink);
    for (int i=0; i<3; ++i)
        op1f_paint_box(c,25+5*i,32-i*4,3,4+i*4,glass);
    op1f_paint_text(c,48,22,title,glass,2);
    op1f_paint_text(c,216,26,pageName,glass,1);
}

void lcdDigit(void* c, int x, int d) {
    // a..g, with the three horizontal segments first in drawing order.
    static const unsigned char code[] = {63,6,91,79,102,109,125,7,127,111};
    static const unsigned char bars[][5] = {
        {2,0,7,2,1},{2,8,7,2,64},{2,16,7,2,8},
        {0,2,2,6,32},{9,2,2,6,2},{0,10,2,6,16},{9,10,2,6,4}
    };
    for (auto& b : bars)
        op1f_paint_box(c,x+b[0],103+b[1],b[2],b[3],(code[d]&b[4]) ? ink : ghost);
}

void scope(void* c, unsigned shape) {
    const unsigned wave = shape < 7 ? shape : shape-7;
    op1f_paint_box(c,250,51,208,40,ghost);
    for (int i=0; i<9; ++i) op1f_paint_box(c,257+24*i,69,2,4,edge);
    // Two periods, including the edge crossing phase zero.
    int last = -1;
    for (int i=0; i<128; ++i) {
        int y = pulses[(wave << 9) + ((i&63) << 3)] ? 57 : 82;
        int x = 257 + (3*i>>1);
        if (i && last != y) op1f_paint_box(c,x,57,3,28,ink);
        op1f_paint_box(c,x,y,3,3,ink);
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
        op1f_paint_text(c,251,105,"SHIFT + SEQ",ink,1);
        op1f_paint_text(c,354,105,"VL1-KEYS",ink,2);
        op1f_paint_text(c,251,117,"SELECT + ON",ink,1);
        return;
    }
    op1f_paint_text(c,251,102,count == Melody::Capacity ? "FULL" : "MEMORY",ink,1);
    for (int i=0; i<20; ++i)
        op1f_paint_box(c,251+5*i,115,4,7,unsigned(i*5)<count ? ink : ghost);
    char digits[5];
    number(digits,pos);
    int x = 369 + (pos<10 ? 24 : pos<100 ? 12 : 0);
    op1f_paint_text(c,x,106,digits,ink,2);
    op1f_paint_text(c,406,106,"/",edge,2);
    number(digits,count);
    op1f_paint_text(c,423,106,digits,ink,2);
}

void draw(void* c, unsigned p, const int* d) {
    panel(c,pages[p]);
    transport(c);
    op1f_paint_text(c,24,51,"INSTRUMENT",ink,1);
    op1f_paint_text(c,23,65,names[d[0]],ink,3);
    scope(c,d[0]);
    op1f_paint_text(c,24,109,"ADSR",ink,1);
    for (int i=0; i<8; ++i) {
        int x = 66 + 20*i + (i>=4 ? 6 : 0);
        lcdDigit(c,x,d[i]);
        if (p==unsigned(i>>2)) op1f_paint_box(c,x,125,11,2,ink);
    }
    for (int k=0; k<4; ++k) {
        int x=14+116*k, i=4*p+k;
        op1f_paint_box(c,x,150,104,4,colors[k]);
        op1f_paint_text(c,x,161,labels[i],colors[k],2);
        char value[6];
        number(value,d[i]);
        op1f_paint_text(c,x,185,value,ivory,3);
        if (i<8) {
            for (int j=0; j<10; ++j)
                op1f_paint_box(c,x+35+7*j,196-j,4,10+j,j<=d[i] ? colors[k] : OP1F_COLOUR(61,67,70));
        }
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
    op1f_paint_box(c,141,51,317,79,ghost);
    for (unsigned i=0; i<16; ++i) {
        int x=148+19*i;
        bool current=first+i+1==s.pos;
        if (current) op1f_paint_box(c,x-1,55,17,71,ink);
        else if (!(i&3)) op1f_paint_box(c,x-4,56,1,69,edge);
        op1f_paint_box(c,x+5,118,5,3,current ? glass : edge);
        if (i>=n) continue;
        int offset=(int(notes[i])-mid)*scale;
        int y=84-(offset>24 ? 24 : offset< -24 ? -24 : offset);
        op1f_paint_box(c,x+1,y,13,6,current ? glass : ink);
    }
}

void drawSequencer(void* c) {
    Position s=position();
    panel(c,"SYNTH SEQUENCER","VL1-KEYS");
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
    op1f_paint_text(c,24,98,s.count==Melody::Capacity ? "STEP   FULL" : "STEP   MEMORY",ink,1);
    char digits[5];
    number(digits,s.pos);
    op1f_paint_text(c,24,111,digits,ink,2);
    op1f_paint_text(c,63,111,"/",edge,2);
    number(digits,s.count);
    op1f_paint_text(c,84,111,digits,ink,2);
    sequenceWindow(c,s);
    static const char keys[][10]={"REC","PLAY","STOP","LIFT DROP"};
    static const char action[][10]={"NEW TAKE","LOOP","RESET","ONE KEY"};
    for (int i=0; i<4; ++i) {
        int x=14+116*i;
        unsigned col=colors[i==0 ? 3 : i==3 ? 0 : i];
        bool active=s.enabled && i==(s.mode==Recording ? 0 : s.mode==Playing ? 1 : s.held ? 3 : 2);
        op1f_paint_box(c,x,151,106,active ? 5 : 2,col);
        op1f_paint_text(c,x,165,keys[i],col,2);
        op1f_paint_text(c,x,193,action[i],ivory,1);
    }
}
