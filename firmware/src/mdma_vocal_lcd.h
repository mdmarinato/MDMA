/* SPDX-License-Identifier: GPL-3.0-only */
static void vocal_keyboard(void)
{
    uint16_t ink=list_ink(LAYER_COUNT+POST_VOCAL);
    panel_header("VOCAL",ink);
    char text[22],count[10],symbol[2]={0};
    char *p=panel_uint(count,vocal_len);
    memcpy(p,"/40",4);
    panel_text(15,55,1,ink,ALIGN_LEFT,"TYPE A PHRASE");
    panel_text(224,55,1,PANEL_OFF,ALIGN_RIGHT,count);
    panel_row(64,42,false,ink);
    for(unsigned row=0;row<2;row++){
        unsigned n=0;
        while(n<20 && row*20+n<vocal_len){text[n]=vocal_draft[row*20+n];n++;}
        text[n]=0;
        panel_text(16,79+18*row,1,C_WHITE,ALIGN_LEFT,text);
    }
    if(vocal_pick<VOCAL_DONE)symbol[0]=vocal_letters[vocal_pick];
    const char *choice=vocal_pick==VOCAL_DONE?"DONE":vocal_pick==VOCAL_DELETE?"DELETE":
                       symbol[0]==' '?"SPACE":symbol;
    panel_row(116,39,true,ink);
    panel_text(120,141,2,C_WHITE,ALIGN_CENTER,choice);
    panel_text(120,173,1,ink,ALIGN_CENTER,"SELECT LETTER   OCT+ ADD");
    panel_text(120,193,1,PANEL_OFF,ALIGN_CENTER,"ENV DELETE    REC CLEAR TEXT");
    panel_hint(panel_event?panel_event:"SEL APPLY AND PLAY    OCT- CANCEL",PANEL_OFF);
}
