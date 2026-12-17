/* SPDX-License-Identifier: GPL-3.0-only */
/* Export the actual defaults and hit masks. Read the browser's work back with the same decoder. */
#define main previous_test_main
#include "test-panel.c"
#undef main
int main(int argc,char **argv)
{
    uint8_t record[GROOVE_RECORD];
    panel_defaults();
    if(argc>1){
        assert(fread(record,1,sizeof record,stdin)==sizeof record && getchar()==EOF);
        if(!strcmp(argv[1],"--reject")){
            assert(!project_load(record,sizeof record,false));
            return 0;
        }
        assert(project_load(record,sizeof record,true));
        assert(project_encode(record));
        fwrite(record,1,sizeof record,stdout);
        return 0;
    }
    for(unsigned bank=0;bank<FACTORY_COUNT+RECIPE_COUNT;bank++){
        unsigned city=bank<FACTORY_COUNT?bank:FACTORY_COUNT;
        city_count=FACTORY_COUNT+1;
        city_recipe[city]=bank<FACTORY_COUNT?0:bank-FACTORY_COUNT+1;
        panel_reset_city(city);
        groove_encode(record);
        puts(panel_city_name(city));
        fwrite(record+8+city*GROOVE_CITY_BYTES,1,GROOVE_CITY_BYTES,stdout);
        for(unsigned slot=0;slot<32;slot++)
            for(unsigned lane=0;lane<6;lane++){
                unsigned word=groove_patterns[bank][slot%4][slot/4].hit[lane];
                putchar(word&255);putchar(word>>8);
            }
    }
}
