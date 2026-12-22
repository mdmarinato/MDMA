/* SPDX-License-Identifier: GPL-3.0-only */
/* Only the foreground edits these snapshots. The active synth reads its
 * existing controls. No sample PCM, voices or drafts enter project storage. */
typedef struct {
    char phrase[VOCAL_CHARS+1],draft[VOCAL_CHARS+1];
    uint8_t controls[4],mode,pick,editing;
    uint16_t voice_steps;
    int8_t voice_step_pitch[16];
    PostControls post[POST_COUNT];
    uint8_t modulation[POST_COUNT][SESSION_MOD_BYTES];
    SamplePattern steps;
    uint8_t knobs[CREATIVE_KNOBS],last,playback,beat_mode;
} CitySession;
static CitySession sessions[CITY_COUNT];

static void vocal_load_draft(unsigned city)
{
    const CitySession *s=&sessions[city];
    memcpy(vocal_draft,s->editing?s->draft:vocal_text,sizeof vocal_draft);
    vocal_len=0;
    while(vocal_draft[vocal_len])++vocal_len;
    vocal_pick=s->editing?s->pick:0;
    panel_event=0;
}

static void session_recall(unsigned city)
{
    const CitySession *s=&sessions[city];
    const uint8_t defaults[]=CLIP_DEFAULTS;
    const uint8_t voice[]=VOCAL_DEFAULT_CONTROLS;
    const bool used=s->phrase[0]!=0;
    if(vocal_active!=SAY_BOOT)vocal_send(SAY_STOP,0);
    static const char initial[VOCAL_CHARS+1]=VOCAL_DEFAULT_TEXT;
    memcpy(vocal_text,used?s->phrase:initial,sizeof vocal_text);
    vocal_compile(vocal_text);
    for(unsigned i=0;i<4;i++)vocal_control[i]=used?s->controls[i]:voice[i];
    vocal_beat_on=false;
    vocal_steps=used?s->voice_steps:VOCAL_DEFAULT_STEPS;
    for(unsigned i=0;i<16;i++)vocal_step_pitch[i]=s->voice_step_pitch[i];
    vocal_mode=s->mode;
    if(vocal_typing)vocal_load_draft(city);

    /* Publish the pattern mode last. Never resume solo, record or clear
     * just because the player selected another city. */
    SamplePattern steps=used?s->steps:(SamplePattern)SAMPLE_DEFAULTS;
    const unsigned mode=steps.mode;
    steps.mode=SAMPLE_FREE;
    steps.playhead=16;
    steps.solo=steps.derived=0;
    sample_pattern.mode=SAMPLE_FREE;
    sample_pattern=steps;
    for(unsigned i=0;i<CREATIVE_KNOBS;i++)creative_set(i,used?s->knobs[i]:defaults[i]);
    sample_last=used?s->last:CREATIVE_LOOP;
    const unsigned next_playback=used?s->playback:SAMPLE_LOOP;
    if(sample_playback!=next_playback && creative_playing(creative_state()))creative_action(CREATIVE_LIVE);
    sample_playback=next_playback;
    sample_beat_mode=used && s->beat_mode?s->beat_mode:SAMPLE_DERIVE;
    sample_pattern.mode=mode;
    for(unsigned i=0;i<POST_COUNT;i++)post_controls[i]=used?s->post[i]:(PostControls)POST_DEFAULTS;
    static const uint8_t neutral[]=SESSION_MOD_DEFAULTS;
    for(unsigned i=0;i<POST_COUNT;i++)
        for(unsigned k=0;k<SESSION_MOD_BYTES;k++)session_mod[i][k]=used?s->modulation[i][k]:neutral[k];
    ++post_generation;
    clear_armed=false;
}

static void session_change(unsigned city)
{
    if(city==active_city)return;
    CitySession *s=&sessions[active_city];
    memcpy(s->phrase,vocal_text,sizeof s->phrase);
    for(unsigned i=0;i<4;i++)s->controls[i]=vocal_control[i];
    s->mode=vocal_mode;
    s->voice_steps=vocal_steps;
    for(unsigned i=0;i<16;i++)s->voice_step_pitch[i]=vocal_step_pitch[i];
    if(vocal_typing){
        memcpy(s->draft,vocal_draft,sizeof s->draft);
        s->pick=vocal_pick;
        s->editing=1;
    }
    memcpy(s->post,post_controls,sizeof s->post);
    for(unsigned i=0;i<POST_COUNT;i++)
        for(unsigned k=0;k<SESSION_MOD_BYTES;k++)s->modulation[i][k]=session_mod[i][k];
    s->steps=sample_pattern;
    for(unsigned i=0;i<CREATIVE_KNOBS;i++)s->knobs[i]=creative_get(i);
    s->last=sample_last;
    s->playback=sample_playback;s->beat_mode=sample_beat_mode;
    session_recall(city);
}
