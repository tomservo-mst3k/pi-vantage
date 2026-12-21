#include "version.h"   /* 0.2: the release name from one place, not a compiler flag */
#include "main.h"
#include "globals.h"
#include "twk.h"

extern char rompath[512];
extern char samplepath[512];


static char yesno[][4]={"no","yes"};
//trys to load
//basedir\subdir\filename
//or
//basedir\subdir.zip
int loadfileorzip(char *filename,char *basedir,char *subdir,pBYTE *outbuf,DWORD *len)
{
   FILE *fin;
   char buffer[512];
//try simple case first
   sprintf(buffer,"%s/%s/%s",basedir,subdir,filename);
   fin=fopen(buffer,"rb");
   if(fin)
   {
//got it, get the length
      fseek(fin,0,SEEK_END);
      *len=ftell(fin);
      fseek(fin,0,SEEK_SET);
//allocate space for it
      *outbuf=myalloc(*len);
      if(!outbuf)
      {
         fclose(fin);
         return FALSE;
      }
//read it all in
      fread(*outbuf,1,*len,fin);
      fclose(fin);
      return TRUE;
   }
//try zip
   sprintf(buffer,"%s/%s.zip",basedir,subdir);
   if(!loadzipfile(buffer,filename,outbuf,len))
      return TRUE;
   return FALSE;
}


int loadsamples(void)
{
   pBYTE buf;
   DWORD len;
   int i=0;

   while(*pBoard->boardSample[i].sample)
   {
      if(loadfileorzip(pBoard->boardSample[i].sample,samplepath,pBoard->samplename,&buf,&len))
      {
         loginfo("Found sample %s",pBoard->boardSample[i].sample);
         readsample(buf,len);
         myfree(buf);
      }
      else
      {
         loginfo("unable to find sample %s",pBoard->boardSample[i].sample);
         setblanksample();
      }
      i++;
   }
   return TRUE;
}

int loadroms(char * basename,pROMSTRUCT pROMS,pBYTE pxCode)
{
   int i=0;
   pBYTE buf;
   DWORD len;
   int ret=TRUE;

   while(pROMS[i].size)
   {

      if(loadfileorzip(pROMS[i].filename,rompath,basename,&buf,&len))
      {
         readrom(&pROMS[i],buf,pxCode);
         myfree(buf);
      }
      else
      {
         if(loadfileorzip(pROMS[i].filename,rompath,pBoard->name,&buf,&len))
         {
            readrom(&pROMS[i],buf,pxCode);
            myfree(buf);
         }
         else
         {
            printf("Unable to open ROM file ROM :%s\n",pROMS[i].filename);
            ret=FALSE;
         }
      }
      i++;
   }
   return ret;
}

void readrom(pROMSTRUCT pROM,pBYTE buf,pBYTE pxCode)
{
   pBYTE pWork;

   pWork=pxCode+pROM->start;
   buf+=pROM->offset;
   memcpy(pWork,buf,pROM->size);
}

int loadrom(char * basename,pROMSTRUCT pROM,pBYTE pxCode)
{
   FILE *fin;
   pBYTE pWork;

   char buffer[256];

   pWork=pxCode+pROM->start;

   sprintf(buffer,"roms/%s/%s",basename,pROM->filename);
   fin=fopen(buffer,"rb");
   if(!fin)
      return FALSE;
   fseek(fin,pROM->offset,SEEK_SET);
   fread(pWork,1,pROM->size,fin);
   fclose(fin);
   return TRUE;

}


/* a line "name=value" names this key exactly: "fourwayall=no" is not
   "fourway" (the original matched any line containing the name) */
static int cfgkey(const char *line,const char *name)
{
   size_t n=strlen(name);
   while(*line==' '||*line=='\t') line++;
   if(strncmp(line,name,n)) return 0;
   line+=n;
   while(*line==' '||*line=='\t') line++;
   return *line=='=';
}

void readcfgfile(pCONFIGITEM configs,pCONFIGITEM configvals,pTEXTITEM textvals)
{
   int cidx;
   FILE *fin;
   char buffer[256];
   char workbuf[256];
   char *work;
   char *itemval;

   fin=fopen("vantage.cfg","rt");

   if(fin)
   {
      while(fgets(buffer,255,fin))
      {
         if(buffer[0]!='#')
         {
            buffer[strcspn(buffer,"\r\n")]=0;
            cidx=0;
            {  /* lower-case the key only: folder names keep their case */
               char *e=strchr(buffer,'=');
               if(e) { *e=0; strlwr(buffer); *e='='; } else strlwr(buffer);
            }
            while(textvals[cidx].pvalue)
            {
               if(cfgkey(buffer,textvals[cidx].name))
                  if((itemval=getitem(workbuf,buffer,1,255,'=')))
                     strcpy(textvals[cidx].pvalue,itemval);
               cidx++;
            }


            cidx=0;
            while(configs[cidx].pvalue)
            {
               if(cfgkey(buffer,configs[cidx].name))
               {
                  if((itemval=getitem(workbuf,buffer,1,255,'=')))
                  {
                     if(!stricmp(itemval,"yes"))
                     {
                        *configs[cidx].pvalue=1;
                        configs[cidx].defval=1;
                        if(configs[cidx].overidevalue)
                           *configs[cidx].overidevalue=0;
                     }
                     else
                     {
                        configs[cidx].defval=0;
                        *configs[cidx].pvalue=0;
                     }
                  }
                  loginfo("def value read in for %s=%d (%s)",configs[cidx].name,
                     configs[cidx].defval,buffer);

               }
               cidx++;
            }
            cidx=0;
            while(configvals[cidx].pvalue)
            {
               if(cfgkey(buffer,configvals[cidx].name))
               {
                  work=getitem(workbuf,buffer,1,255,'=');
                  if(work)
                  {
                     configvals[cidx].defval=atoi(work);
                     *configvals[cidx].pvalue=atoi(work);
                  }
               }
               cidx++;
            }
         }
      }
      fclose(fin);
   }
   readtweakvals();
}

void writecfgfile(pCONFIGITEM configs,pCONFIGITEM configvals,pTEXTITEM textvals)
{
   int cidx;

   FILE *fCfg;
   fCfg=fopen("vantage.cfg","wt");
   if(fCfg)
   {
      fprintf(fCfg,"######################################\n# pi-VAntAGE %s - Config File #\n######################################\n\n",VT_RELEASE);
      cidx=0;
      while(textvals[cidx].pvalue)
      {
         fprintf(fCfg,"#%s\n",textvals[cidx].comment);
         fprintf(fCfg,"%s=%s\n\n",textvals[cidx].name,textvals[cidx].pvalue);
         cidx++;
      }

      cidx=0;
      while(configs[cidx].pvalue)
      {
         if(configs[cidx].writetocfg)
         {
            fprintf(fCfg,"#%s\n",configs[cidx].comment);
            if(configs[cidx].setbycommand)
               fprintf(fCfg,"%s=%s\n\n",configs[cidx].name,yesno[configs[cidx].defval]);
            else
               fprintf(fCfg,"%s=%s\n\n",configs[cidx].name,yesno[*configs[cidx].pvalue]);


         }
         cidx++;
      }

      cidx=0;
      while(configvals[cidx].pvalue)
      {
         if(configvals[cidx].writetocfg)
         {
            fprintf(fCfg,"#%s\n",configvals[cidx].comment);

            if(configvals[cidx].setbycommand)
               fprintf(fCfg,"%s=%d\n\n",configvals[cidx].name,configvals[cidx].defval);
            else
               fprintf(fCfg,"%s=%d\n\n",configvals[cidx].name,*configvals[cidx].pvalue);
         }
         cidx++;
      }
      cidx=0;
      fclose(fCfg);
      writetweakvals();
   }
}

int getitemcount(char *in,char sep)
{
	int ret=0;
	char szSep[2];
	szSep[0]=sep;
	szSep[1]=0;

	while((in=strstr(in,szSep))!=NULL)
	{
		ret++;
		in++;
	}
	ret++;
	return ret;
}



char *getitem(char *out,char *in,int nindex,int bsize,char sep)
{
	int n;
	char *pWork;
	char *pWork2;
	char szSep[2];
	szSep[0]=sep;
	szSep[1]=0;

	pWork=in;

	for(n=0;n<nindex;n++)
	{
		pWork=strstr(pWork,szSep);
		if(pWork)
			pWork++;
	}
	if(pWork)
	{
		strncpy(out,pWork,bsize);
	}
	else
	{
		strncpy(out,in,bsize);
	}

	n=bsize;
	while(n>0&&(!out[n]||isspace(out[n])))
	{
		out[n]=0;
		n--;
	}

	pWork=out;
	while(isspace(*pWork))
		pWork++;
	pWork2=strstr(out,szSep);

	if(pWork2)
		*pWork2=0;

	return pWork;

}

void loginfo(char *buffer,...)
{
   if(logging)
   {
      va_list args;
      va_start(args,buffer);
      vfprintf(fLogFile,buffer,args);
      va_end(args);
      fputs("\n",fLogFile);
   }
}
