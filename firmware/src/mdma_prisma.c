/* SPDX-License-Identifier: GPL-3.0-only */
/* Prisma display alphabet by mdmarinato. Seven columns, nine rows. The
 * large face rounds exposed corners at the LCD's native pixel resolution. */
static const uint8_t prisma_face[][9]={
    {30,63,115,99,99,127,127,99,99},   /* A */
    {126,127,99,102,124,102,99,127,126},
    {30,63,115,96,96,96,115,63,30},
    {124,126,103,99,99,99,103,126,124},
    {63,127,96,96,124,96,96,127,63},
    {63,127,96,96,124,124,96,96,96},
    {30,63,115,96,111,99,115,63,30},
    {99,99,99,99,127,127,99,99,99},
    {63,63,12,12,12,12,12,63,63},
    {31,31,6,6,6,6,102,126,60},
    {99,103,110,124,120,124,110,103,99},
    {96,96,96,96,96,96,112,63,31},
    {99,119,127,127,107,99,99,99,99},
    {99,115,123,123,111,111,103,99,99},
    {28,62,119,99,99,99,119,62,28},
    {126,127,99,99,127,126,96,96,96},
    {28,62,119,99,99,107,119,62,29},
    {126,127,99,99,126,124,110,103,99},
    {31,63,112,96,62,3,7,126,124},
    {127,127,28,28,28,28,28,28,28},
    {99,99,99,99,99,99,119,62,28},
    {99,99,99,99,119,54,62,28,8},
    {99,99,99,99,107,127,127,119,99},
    {99,99,119,62,28,62,119,99,99},
    {99,99,119,62,28,28,28,28,28},
    {127,127,7,14,28,56,112,127,127},
    {28,62,119,99,99,99,119,62,28},  /* 0 */
    {12,28,60,12,12,12,12,63,63},
    {62,127,99,7,14,28,56,127,127},
    {126,127,3,7,30,7,3,127,126},
    {6,14,30,54,102,127,127,6,6},
    {127,127,96,126,127,3,3,127,126},
    {30,62,112,126,127,99,99,127,62},
    {127,127,3,7,14,28,24,24,24},
    {62,127,99,119,62,119,99,127,62},
    {62,127,99,99,127,63,7,62,60},
    {0,0,0,0,0,0,0,24,24},             /* . */
    {0,0,0,0,62,62,0,0,0},             /* - */
    {0,0,8,8,62,62,8,8,0},             /* + */
    {97,98,4,4,8,16,16,35,67},         /* % */
    {1,3,6,6,12,24,24,48,96},          /* / */
    {0,48,24,12,6,12,24,48,0},         /* > */
    {0,24,24,0,0,0,24,24,0},           /* : */
    {0,18,18,127,18,127,36,36,0},      /* # */
};
static void prisma_word(int x,int y,const char *text,int scale,uint16_t ink)
{
#ifdef MDMA_TEXT_BOUNDS
    if(*text)MDMA_TEXT_BOUNDS(x,y,(8*(int)panel_text_length(text)-1)*scale,9*scale,text);
#endif
    for(;*text;text++,x+=8*scale){
        int index=*text>='A' && *text<='Z'?*text-'A':
                  *text>='0' && *text<='9'?26+*text-'0':-1;
        if(index<0){
            const char *symbols=".-+%/>:#";
            for(unsigned j=0;symbols[j];j++)if(*text==symbols[j])index=36+j;
            if(index<0)continue;
        }
        const uint8_t *g=prisma_face[index];
        for(int row=0;row<9;row++){
            for(int col=0;col<7;col++){
                unsigned bit=64u>>col;
                if(!(g[row]&bit))continue;
                int px=x+col*scale,py=y+row*scale;
                if(scale==1){cv_pset(px,py,ink);continue;}
                if(panel_skin==SKIN_FRACTAL){
                    /* A heavy angular face with a two-tone printed baseline. */
                    cv_rect(px,py,2,2,ink);
                    if(row==8)cv_rect(px,py+1,2,1,RGB(161,96,255));
                    continue;
                }
                bool left=g[row]&(bit<<1),right=g[row]&(bit>>1);
                bool top=row && (g[row-1]&bit),bottom=row<8 && (g[row+1]&bit);
                if(top||left)cv_pset(px,py,ink);
                if(top||right)cv_pset(px+1,py,ink);
                if(bottom||left)cv_pset(px,py+1,ink);
                if(bottom||right)cv_pset(px+1,py+1,ink);
            }
        }
    }
}
static void soft_rect(int x,int y,int w,int h,uint16_t colour)
{
    /* Clip each span before taking a canvas address. Partial redraws
     * also use this path with a small, non-square canvas. */
    if(w<=0 || h<=0 || w>240 || h>240)return;
    if(y+cv_oy+h<=0 || y+cv_oy>=(int)cv_h)return;
    const int radius=h>=12?4:2;
    for(int row=0;row<h;row++){
        int edge=row<h-1-row?row:h-1-row;
        int inset=edge==0?radius:edge==1?radius/2:0;
        int left=x+inset,right=x+w-inset;
        if(panel_skin==SKIN_FRACTAL){
            /* Bevel opposite corners. Keep the centre clear on tiny steps. */
            int cut=radius<w/2?radius:w/2;
            left=x+(row>=h-cut?row-h+cut+1:0);
            right=x+w-(row<cut?cut-row:0);
        }
        if(left<0)left=0;
        if(right>(int)cv_w)right=(int)cv_w;
        int py=y+row+cv_oy;
        if(left>=right || (unsigned)py>=cv_h)continue;
        unsigned first=(unsigned)py*cv_w+(unsigned)left;
        unsigned n=(unsigned)(right-left);
        if(first>=sizeof cv_px/sizeof *cv_px || n>sizeof cv_px/sizeof *cv_px-first)continue;
        uint16_t pixel=(uint16_t)((colour>>8)|(colour<<8));
        for(unsigned i=0;i<n;i++)cv_px[first+i]=pixel;
    }
}
