#include "boot.h"

void FreeConfigEntries(CONFIGENTRY *entry)
{
	while (entry) {
		CONFIGENTRY *next = entry->nextConfigEntry;
		FreeConfigEntries(entry->nestedConfigEntry);
		free(entry);
		entry = next;
	}
}

CONFIGENTRY *ParseConfig(char *szBuffer, unsigned int fileLen, char *szPath) {
	char *linePtr;
	char *currentPos = szBuffer;
	char *defaultTitle=NULL;

	CONFIGENTRY *rootEntry = (CONFIGENTRY*)malloc(sizeof(CONFIGENTRY));
	CONFIGENTRY *currentEntry = rootEntry;

	if (!rootEntry)
		goto exhausted;
	memset(rootEntry,0x00,sizeof(CONFIGENTRY));
	//Null terminate the input data
	//Caller should have allocated an extra byte at the end of the array to enable us to do this.
	*(szBuffer+fileLen)=0;

	for (linePtr = (char *)strsep(&currentPos, "\n"); linePtr != NULL; linePtr = (char *)strsep(&currentPos, "\n")) {
		char *param, *paramdata;
		char *p;

		param = (char *)strsep(&linePtr," \t");

		if (!linePtr) continue;
		p=linePtr;
		//Strip off leading whitespace
		while (isspace(*p)) p++;

		if (!*p) continue;
		paramdata = p;

		//Strip off trailing whitespace
		p=paramdata+strlen(paramdata)-1;
		while (p!=paramdata && isspace(*p)) p--;
		*(p+1)=0;

		if (!strncmp(param,"title",5)) {
			//Do we already have a title in this entry?
			//If so, this is the start of a new 'bootitem'.
			//Otherwise, it begins a whole new entry
			if (strlen(currentEntry->title)==0) {
				strncpy(currentEntry->title, paramdata, sizeof(currentEntry->title) - 1);
			}
			else {
				currentEntry->nextConfigEntry = malloc(sizeof(CONFIGENTRY));
				if (!currentEntry->nextConfigEntry)
					goto exhausted;
				memset(currentEntry->nextConfigEntry, 0x00, sizeof(CONFIGENTRY));
				currentEntry = (CONFIGENTRY*)currentEntry->nextConfigEntry;
				strncpy(currentEntry->title, paramdata, sizeof(currentEntry->title) - 1);
			}
			currentEntry->bootSystem = SYS_LINUX;
		}
		else if (!strncmp(param,"kernel",6)) {
			//Handle 'xbox-os' naming conventions
			chrreplace(paramdata, '\\', '/');

			if (szPath!=NULL) {
				sprintf(currentEntry->opt.Linux.szKernel, "%s/%s", szPath, paramdata);
			}
			else {
				//Add a leading slash, if the path name does not already contain one
				if (*paramdata=='/') sprintf(currentEntry->opt.Linux.szKernel, "%s", paramdata);
				else sprintf(currentEntry->opt.Linux.szKernel, "/%s", paramdata);
			}
		}
		else if (!strncmp(param,"initrd",6)) {
			//Handle 'xbox-os' naming conventions
			chrreplace(paramdata, '\\', '/');

			if (!strncmp(paramdata,"no",2)) {
				//Ugly, but backwards compatible
				//This means no initrd
				continue;
			}

			if (szPath!=NULL) {
				sprintf(currentEntry->opt.Linux.szInitrd, "%s/%s", szPath, paramdata);
			}
			else {
				//Add a leading slash, if the path name does not already contain one
				if (*paramdata=='/') sprintf(currentEntry->opt.Linux.szInitrd, "%s", paramdata);
				else sprintf(currentEntry->opt.Linux.szInitrd, "/%s", paramdata);
			}
		}
		else if (!strcmp(param, "hddudma")) {
			if (!strcmp(paramdata, "4") || !strcmp(paramdata, "5"))
				currentEntry->opt.Linux.hddUdma = paramdata[0] - '0';
			else {
				currentEntry->opt.Linux.hddUdma = 2;
				if (strcmp(paramdata, "2"))
					printk("Invalid hddudma setting, using UDMA2\n");
			}
		}
		else if (!strncmp(param,"append",6)) {
			strncpy(currentEntry->opt.Linux.szAppend, paramdata, strlen(paramdata));
		}
		else if (!strncmp(param,"default",7)) {
			defaultTitle = paramdata;
		}
	}

	if (defaultTitle!=NULL) {
		//A default entry was specified. Find it and mark it default.
		for (currentEntry = rootEntry; currentEntry!=NULL; currentEntry = currentEntry->nextConfigEntry) {
			if (!strncmp(currentEntry->title, defaultTitle, strlen(defaultTitle))) {
				currentEntry->isDefault = 1;
				break;
			}
		}
	}

	return rootEntry;

exhausted:
	printk("Out of memory reading boot entries\n");
	FreeConfigEntries(rootEntry);
	return NULL;
}
