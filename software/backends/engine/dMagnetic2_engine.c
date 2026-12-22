//
// BSD 2-Clause License
//
// Copyright (c) 2024, dettus@dettus.net
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are met:
//
// 1. Redistributions of source code must retain the above copyright notice, this
//    list of conditions and the following disclaimer.
//
// 2. Redistributions in binary form must reproduce the above copyright notice,
//    this list of conditions and the following disclaimer in the documentation
//    and/or other materials provided with the distribution.
// 
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
// AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
// IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
// FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
// DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
// SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
// CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
// OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.


#include "dMagnetic2_errorcodes.h"
#include "dMagnetic2_engine.h"
#include "dMagnetic2_shared.h"
#include "dMagnetic2_engine_shared.h"
#include "dMagnetic2_engine_linea.h"
#include "dMagnetic2_engine_vm68k.h"
#include <string.h>


#define	MAGIC		0x28844


typedef struct _tdMagnetic2_game_context
{
	tVM68k	vm68k;
	tVMLineA linea;
} tdMagnetic2_game_context;

typedef struct _tdMagnetic2_engine_handle
{
	unsigned int magic;
	char inputbuf[DMAGNETIC2_SIZE_INPUTBUF];
	// add one byte for 0 termination
	char outputbuf[DMAGNETIC2_SIZE_OUTPUTBUF+1];
	char titlebuf[DMAGNETIC2_SIZE_TITLEBUF+1];
	char picnamebuf[DMAGNETIC2_SIZE_PICNAMEBUF+1];
	int picturenum;
	char filenamebuf[DMAGNETIC2_SIZE_FILENAMEBUF+1];


	



	int inputlevel;
	int outputlevel;
	int titlelevel;
	int picnamelevel;
	int filenamelevel;

	unsigned int status_flags;

	tdMagnetic2_game_context	game_context;
} tdMagnetic2_engine_handle;

int dMagnetic2_engine_get_size(int *pBytes)
{
	if (pBytes==NULL)
	{
		return DMAGNETIC2_ERROR_NULLPTR;
	}
	*pBytes=sizeof(tdMagnetic2_engine_handle);
	return DMAGNETIC2_OK;
}

int dMagnetic2_engine_init(void *pHandle)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;

	memset(pThis,0,sizeof(tdMagnetic2_engine_handle));
	pThis->magic=MAGIC;

	return DMAGNETIC2_OK;
}

int dMagnetic2_engine_set_mag(void *pHandle,unsigned char* pMagBuf)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	int retval;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}


	retval=dMagnetic2_engine_vm68k_init(&(pThis->game_context.vm68k),pMagBuf);
	if (retval!=DMAGNETIC2_OK)
	{
		return retval;
	}
	retval=dMagnetic2_engine_linea_init(&(pThis->game_context.linea),pMagBuf);
	if (retval!=DMAGNETIC2_OK)
	{
		return retval;
	}
	retval=dMagnetic2_engine_linea_link_communication(&(pThis->game_context.linea),&(pThis->game_context.vm68k),
		pThis->inputbuf,&(pThis->inputlevel),
		pThis->outputbuf,&(pThis->outputlevel),
		pThis->titlebuf,&(pThis->titlelevel),
		pThis->picnamebuf,&(pThis->picnamelevel),&(pThis->picturenum),
		pThis->filenamebuf,&(pThis->filenamelevel)
	);
	return retval;
	
		
}

// a fixed seed for the random generator, so a game plays the same each time (tests, a player's chosen seed).
// after set_mag, which starts the generator anew
int dMagnetic2_engine_set_random_seed(void *pHandle,unsigned int seed)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}
	pThis->game_context.linea.random_state=seed;
	return DMAGNETIC2_OK;
}

// how the random generator advances on input: 0 once a line (the default), 1 for each character read, as
// dMagnetic 0.36 and Magnetic 2.3 do (the same seed then brings the same random events as there). after set_mag
// random numbers as magnetic scrolls' own ms-dos interpreter makes them: its generator, nothing advancing it while
// the player types (seed: its clock's cx+dx). for comparing a run with that interpreter's
int dMagnetic2_engine_set_random_as_dos(void *pHandle,int asDos)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}
	pThis->game_context.linea.random_as_dos=asDos;
	return DMAGNETIC2_OK;
}

int dMagnetic2_engine_set_random_per_char(void *pHandle,int perChar)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}
	pThis->game_context.linea.random_per_char=perChar;
	return DMAGNETIC2_OK;
}

// how 0xa0f9 counts what the player carries: 0 as dMagnetic (the default), 1 as Magnetic 2.3, which counts what
// is inside other things too (the weight limits come sooner). after set_mag
int dMagnetic2_engine_set_carried_as_magnetic23(void *pHandle,int on)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}
	pThis->game_context.linea.carried_as_magnetic23=on;
	return DMAGNETIC2_OK;
}

// the state a running game changes, for undo and for continuing later: the virtual machine, what line A keeps
// between instructions, the status and the picture. what set_mag reads from the game file isn't in it, so a state
// goes back into an engine with the same game. in this build's layout: not for another build or machine
#define	STATE_MAGIC	0x64537431	// "dSt1"
typedef struct _tdMagnetic2_engine_state
{
	unsigned int magic;
	int size;
	tVM68k vm68k;
	char lastchar;
	int headlineflagged;
	int capital;
	int jinxterslide;
	tVM68k_slong random_state;
	int random_per_char;
	int random_as_dos;
	int carried_as_magnetic23;
	tVM68k_bool random_mode;
	tVM68k_uword properties_offset;		// these the game sets with its own instructions as it starts
	tVM68k_uword linef_subroutine;
	tVM68k_uword linef_tab;
	tVM68k_uword linef_tabsize;
	tVM68k_uword properties_tab;
	tVM68k_uword properties_size;
	tVM68k_slong interrupted_byteidx;
	tVM68k_ubyte interrupted_bitidx;
	int input_level;
	int input_used;
	unsigned int status_flags;
	int picturenum;
	char picnamebuf[DMAGNETIC2_SIZE_PICNAMEBUF+1];
} tdMagnetic2_engine_state;

// pBuf NULL: only the size
int dMagnetic2_engine_get_state(void *pHandle,int *pSize,void *pBuf)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	tdMagnetic2_engine_state* pState=(tdMagnetic2_engine_state*)pBuf;
	tVMLineA* pLineA;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}
	*pSize=sizeof(tdMagnetic2_engine_state);
	if (pState==NULL) return DMAGNETIC2_OK;
	pLineA=&(pThis->game_context.linea);
	memset(pState,0,sizeof(tdMagnetic2_engine_state));
	pState->magic=STATE_MAGIC;
	pState->size=sizeof(tdMagnetic2_engine_state);
	memcpy(&(pState->vm68k),&(pThis->game_context.vm68k),sizeof(tVM68k));
	pState->lastchar=pLineA->lastchar;
	pState->headlineflagged=pLineA->headlineflagged;
	pState->capital=pLineA->capital;
	pState->jinxterslide=pLineA->jinxterslide;
	pState->random_state=pLineA->random_state;
	pState->random_per_char=pLineA->random_per_char;
	pState->random_as_dos=pLineA->random_as_dos;
	pState->carried_as_magnetic23=pLineA->carried_as_magnetic23;
	pState->random_mode=pLineA->random_mode;
	pState->properties_size=pLineA->properties_size;
	pState->properties_tab=pLineA->properties_tab;
	pState->linef_tabsize=pLineA->linef_tabsize;
	pState->linef_tab=pLineA->linef_tab;
	pState->linef_subroutine=pLineA->linef_subroutine;
	pState->properties_offset=pLineA->properties_offset;
	pState->interrupted_byteidx=pLineA->interrupted_byteidx;
	pState->interrupted_bitidx=pLineA->interrupted_bitidx;
	pState->input_level=pLineA->input_level;
	pState->input_used=pLineA->input_used;
	pState->status_flags=pThis->status_flags;
	pState->picturenum=pThis->picturenum;
	memcpy(pState->picnamebuf,pThis->picnamebuf,sizeof(pState->picnamebuf));
	return DMAGNETIC2_OK;
}

int dMagnetic2_engine_set_state(void *pHandle,int size,void *pBuf)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	tdMagnetic2_engine_state* pState=(tdMagnetic2_engine_state*)pBuf;
	tVMLineA* pLineA;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}
	if (pState==NULL || size!=(int)sizeof(tdMagnetic2_engine_state) || pState->magic!=STATE_MAGIC || pState->size!=size
		|| pState->vm68k.version!=pThis->game_context.vm68k.version)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}
	pLineA=&(pThis->game_context.linea);
	memcpy(&(pThis->game_context.vm68k),&(pState->vm68k),sizeof(tVM68k));
	pLineA->lastchar=pState->lastchar;
	pLineA->headlineflagged=pState->headlineflagged;
	pLineA->capital=pState->capital;
	pLineA->jinxterslide=pState->jinxterslide;
	pLineA->random_state=pState->random_state;
	pLineA->random_per_char=pState->random_per_char;
	pLineA->random_as_dos=pState->random_as_dos;
	pLineA->carried_as_magnetic23=pState->carried_as_magnetic23;
	pLineA->random_mode=pState->random_mode;
	pLineA->properties_size=pState->properties_size;
	pLineA->properties_tab=pState->properties_tab;
	pLineA->linef_tabsize=pState->linef_tabsize;
	pLineA->linef_tab=pState->linef_tab;
	pLineA->linef_subroutine=pState->linef_subroutine;
	pLineA->properties_offset=pState->properties_offset;
	pLineA->interrupted_byteidx=pState->interrupted_byteidx;
	pLineA->interrupted_bitidx=pState->interrupted_bitidx;
	pLineA->input_level=pState->input_level;
	pLineA->input_used=pState->input_used;
	pThis->status_flags=pState->status_flags;
	pThis->picturenum=pState->picturenum;
	memcpy(pThis->picnamebuf,pState->picnamebuf,sizeof(pState->picnamebuf));
	pThis->inputlevel=0;
	pThis->outputlevel=0;
	pThis->titlelevel=0;
	return DMAGNETIC2_OK;
}

// the random generator's state now, as set_random_seed takes it
int dMagnetic2_engine_get_random_seed(void *pHandle,unsigned int *pSeed)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}
	*pSeed=(unsigned int)pThis->game_context.linea.random_state;
	return DMAGNETIC2_OK;
}

int dMagnetic2_engine_new_input(void *pHandle,int len,char* pInput,int *pCnt)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	int i;
	int cnt;

	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}

	cnt=0;
	for (i=0;i<len;i++)
	{
		if (pThis->inputlevel<DMAGNETIC2_SIZE_INPUTBUF)
		{
			pThis->inputbuf[pThis->inputlevel]=pInput[i];
			pThis->inputlevel++;
			cnt++;
		}
	}
	if (len)
	{
		pThis->status_flags&=~DMAGNETIC2_ENGINE_STATUS_WAITING_FOR_INPUT;	// no longer waiting for input
	}
	*pCnt=cnt;	// report back the number of character that have been read
	return DMAGNETIC2_OK;
}

int dMagnetic2_engine_get_text(void *pHandle,char** ppText)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}

	*ppText=&(pThis->outputbuf[0]);
	pThis->outputlevel=0;
	pThis->status_flags&=~DMAGNETIC2_ENGINE_STATUS_NEW_TEXT;
	
	return DMAGNETIC2_OK;
	
}

int dMagnetic2_engine_get_title(void *pHandle,char** ppTitle)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}

	*ppTitle=&(pThis->titlebuf[0]);
	pThis->titlelevel=0;
	pThis->status_flags&=~DMAGNETIC2_ENGINE_STATUS_NEW_TITLE;
	
	return DMAGNETIC2_OK;
	
}
int dMagnetic2_engine_get_picture_num(void *pHandle,int *pPicnum)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}

	*pPicnum=pThis->picturenum;
	pThis->status_flags&=~DMAGNETIC2_ENGINE_STATUS_NEW_PICTURE_NUM;
	
	return DMAGNETIC2_OK;
}
int dMagnetic2_engine_get_picture_name(void *pHandle,char** ppPicname)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}

	*ppPicname=&(pThis->picnamebuf[0]);
	pThis->status_flags&=~DMAGNETIC2_ENGINE_STATUS_NEW_PICTURE_NAME;
	
	return DMAGNETIC2_OK;
}	
// the game's data a save writes, or a load fills (after STATUS_SAVE or STATUS_LOAD, before process goes on): the
// block at A1, D1 bytes long, inside the virtual machine's memory
int dMagnetic2_engine_get_gamedata(void *pHandle,unsigned char** ppData,int *pLen)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	tVM68k* pVM68k;
	unsigned int addr;
	unsigned int len;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}
	pVM68k=&(pThis->game_context.vm68k);
	addr=pVM68k->a[1]&0xffff;
	len=pVM68k->d[1]&0xffff;
	if (addr>=pVM68k->memsize) addr=0;
	if (addr+len>pVM68k->memsize) len=pVM68k->memsize-addr;
	*ppData=&(pVM68k->memory[addr]);
	*pLen=(int)len;
	return DMAGNETIC2_OK;
}

int dMagnetic2_engine_get_window_request(void *pHandle,int *pWindow)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}
	*pWindow=pThis->game_context.linea.window_request;
	pThis->status_flags&=~DMAGNETIC2_ENGINE_STATUS_WINDOW;
	return DMAGNETIC2_OK;
}

int dMagnetic2_engine_get_filename(void *pHandle,char** ppFilename)
{
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}

	*ppFilename=&(pThis->filenamebuf[0]);
	pThis->filenamelevel=0;
	pThis->status_flags&=~(DMAGNETIC2_ENGINE_STATUS_SAVE|DMAGNETIC2_ENGINE_STATUS_LOAD);	// the request is taken
	
	return DMAGNETIC2_OK;
	
}

int dMagnetic2_engine_process(void *pHandle,int singlestep,unsigned int *pStatus)
{
	int retval;
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}
	*pStatus=(pThis->status_flags);
	// check if the virtual machine is waiting for input, but nothing is available at the moment
	if (((pThis->status_flags)&DMAGNETIC2_ENGINE_STATUS_WAITING_FOR_INPUT) && ((pThis->inputlevel)==0))
	{
		return DMAGNETIC2_OK;		// in that case: there is nothing to do
	}
	retval=DMAGNETIC2_OK;
	do
	{
		tVM68k_uword opcode;
		retval=dMagnetic2_engine_vm68k_getNextOpcode(&(pThis->game_context.vm68k),&opcode);
		if (retval==DMAGNETIC2_OK)
		{
			if (dMagnetic2_engine_linea_istrap(&opcode))		// decide which of the two modules this opcode belongs to
			{
				retval=dMagnetic2_engine_linea_singlestep(&(pThis->game_context.linea),opcode,&(pThis->status_flags));
			} else {
				retval=dMagnetic2_engine_vm68k_singlestep(&(pThis->game_context.vm68k),opcode);
			}
		}
	}
	while (	!singlestep
		&& (retval==DMAGNETIC2_OK)
		&& ((pThis->status_flags&DMAGNETIC2_ENGINE_STATUS_WAITING_FOR_INPUT)==0)
		// also back to the caller when it has to act before the game goes on: a save or a load (the data at
		// get_gamedata), quit, restart, or the text buffer filling up (get_text empties it)
		&& ((pThis->status_flags&(DMAGNETIC2_ENGINE_STATUS_SAVE|DMAGNETIC2_ENGINE_STATUS_LOAD|DMAGNETIC2_ENGINE_STATUS_QUIT|DMAGNETIC2_ENGINE_STATUS_RESTART))==0)
		&& (pThis->outputlevel<DMAGNETIC2_SIZE_OUTPUTBUF/2));
	

	*pStatus=(pThis->status_flags);
	return retval;
}
int dMagnetic2_engine_get_regs(void *pHandle,unsigned int* pPcr,unsigned int* pSr, unsigned int *pAregs, unsigned int *pDregs)
{
	int retval;
	tdMagnetic2_engine_handle* pThis=(tdMagnetic2_engine_handle*)pHandle;
	if (pThis->magic!=MAGIC)
	{
		return DMAGNETIC2_ERROR_WRONG_HANDLE;
	}
	retval=DMAGNETIC2_OK;
	if (pPcr!=NULL)
	{
		*pPcr=(unsigned int)pThis->game_context.vm68k.pcr;
	}
	if (pSr!=NULL)
	{
		*pSr=(unsigned int)pThis->game_context.vm68k.sr;
	}
	if (pAregs!=NULL)
	{
		int i;
		for (i=0;i<8;i++)
		{
			pAregs[i]=(unsigned int)pThis->game_context.vm68k.a[i];
		}
	}

	if (pDregs!=NULL)
	{
		int i;
		for (i=0;i<8;i++)
		{
			pDregs[i]=(unsigned int)pThis->game_context.vm68k.d[i];
		}
	}

	return retval;
}

