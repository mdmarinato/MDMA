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
    int a=h>=12?4:2;
    cv_rect(x+a,y,w-2*a,1,colour);
    cv_rect(x+a,y+h-1,w-2*a,1,colour);
    cv_rect(x+a/2,y+1,w-a,1,colour);
    cv_rect(x+a/2,y+h-2,w-a,1,colour);
    cv_rect(x,y+2,w,h-4,colour);
}
static void prisma_title(const char *title,uint16_t ink,const char *tempo,const char *key,const char *master,const char *status)
{
    const unsigned n=panel_text_length(title);
    const int scale=n>8 || (status && n>4)?1:2;
    prisma_word(8,scale==2?4:9,title,scale,ink);
    if(!status){
        const int left=14+n*8*scale;
        if(left<145)cv_rect(left,12,145-left,1,PANEL_DIM);
    }
    panel_text(166,16,1,PANEL_OFF,ALIGN_LEFT,"BPM");
    prisma_word(234-16*panel_text_length(tempo+4),4,tempo+4,2,C_WHITE);
    panel_text(8,34,1,panel_city_colour(active_city),ALIGN_LEFT,panel_city_name(active_city));
    panel_text(166,34,1,PANEL_OFF,ALIGN_RIGHT,key+4);
    prisma_word(233-8*panel_text_length(master+7),26,master+7,1,C_WHITE);
}
