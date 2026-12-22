// BSD 2-Clause License, as the rest of dMagnetic2
//
// a game's text for a list of commands, for comparing interpreters on whole walkthroughs:
//   engine_transcript.app GAME.mag COMMANDS.txt [SEED [PERCHAR [CARRIED]]]
// PERCHAR 1: the random generator advanced for each character read, as Magnetic 2.3; CARRIED 1: what the player
// carries counted as Magnetic 2.3 does
// ROUNDTRIP 1 (a 6th argument): at each input the state goes out, a new engine starts and takes it back (as a
// game continued later); saves and loads the game asks for go to files of their names
// prints the game's text, and "@@<n>: <command>" before each command it reads

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dMagnetic2_errorcodes.h"
#include "dMagnetic2_engine.h"

static unsigned char magbuf[1<<20];

int main(int argc,char** argv)
{
	FILE *f;
	FILE *cmds;
	char line[512];
	void *handle;
	unsigned int status;
	int n;
	int ncmd=0;
	if (argc<3)
	{
		fprintf(stderr,"please run with %s INPUT.mag COMMANDS.txt [SEED [PERCHAR [CARRIED]]]\n",argv[0]);
		return 1;
	}
	f=fopen(argv[1],"rb");
	if (f==NULL) return 1;
	n=fread(magbuf,sizeof(char),sizeof(magbuf),f);
	fclose(f);
	cmds=fopen(argv[2],"r");
	if (cmds==NULL) return 1;
	dMagnetic2_engine_get_size(&n);
	handle=malloc(n);
	dMagnetic2_engine_init(handle);
	dMagnetic2_engine_set_mag(handle,magbuf);
	if (argc>3) dMagnetic2_engine_set_random_seed(handle,(unsigned int)atol(argv[3]));
	if (argc>4) dMagnetic2_engine_set_random_per_char(handle,atoi(argv[4]));
	if (argc>5) dMagnetic2_engine_set_carried_as_magnetic23(handle,atoi(argv[5]));
	int roundtrip=(argc>6) && atoi(argv[6]);
	// D2_RANDOM_DOS=1: random numbers as magnetic scrolls' ms-dos interpreter makes them (SEED: its clock's cx+dx)
	if (getenv("D2_RANDOM_DOS") && atoi(getenv("D2_RANDOM_DOS"))) dMagnetic2_engine_set_random_as_dos(handle,1);
	for (;;)
	{
		dMagnetic2_engine_process(handle,0,&status);
		if (status&DMAGNETIC2_ENGINE_STATUS_NEW_TEXT)
		{
			char *pText;
			dMagnetic2_engine_get_text(handle,&pText);
			fputs(pText,stdout);
		}
		if (status&(DMAGNETIC2_ENGINE_STATUS_SAVE|DMAGNETIC2_ENGINE_STATUS_LOAD))
		{
			char *pName;
			unsigned char *pData;
			int len;
			FILE *g;
			dMagnetic2_engine_get_gamedata(handle,&pData,&len);
			dMagnetic2_engine_get_filename(handle,&pName);
			g=fopen(pName[0]?pName:"default.sav",(status&DMAGNETIC2_ENGINE_STATUS_SAVE)?"wb":"rb");
			if (g!=NULL)
			{
				if (status&DMAGNETIC2_ENGINE_STATUS_SAVE) fwrite(pData,1,len,g); else fread(pData,1,len,g);
				fclose(g);
			}
			continue;
		}
		if (status&(DMAGNETIC2_ENGINE_STATUS_QUIT|DMAGNETIC2_ENGINE_STATUS_RESTART))
		{
			printf("\n@@END\n");
			return 0;
		}
		if (status&DMAGNETIC2_ENGINE_STATUS_WAITING_FOR_INPUT)
		{
			int cnt;
			if (roundtrip)
			{
				static unsigned char *state;
				int size;
				dMagnetic2_engine_get_state(handle,&size,NULL);
				if (state==NULL) state=malloc(size);
				dMagnetic2_engine_get_state(handle,&size,state);
				dMagnetic2_engine_init(handle);
				dMagnetic2_engine_set_mag(handle,magbuf);
				if (dMagnetic2_engine_set_state(handle,size,state)!=DMAGNETIC2_OK)
				{
					printf("\n@@STATE REFUSED\n");
					return 1;
				}
			}
			if (fgets(line,sizeof(line)-1,cmds)==NULL)
			{
				printf("\n@@EOF\n");
				return 0;
			}
			line[strcspn(line,"\n")]=0;
			printf("\n@@%d: %s\n",++ncmd,line);
			strcat(line,"\n");
			dMagnetic2_engine_new_input(handle,strlen(line),line,&cnt);
		}
	}
}
