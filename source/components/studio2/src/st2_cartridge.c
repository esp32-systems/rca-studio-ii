// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      st2_cartridge.c
//      Purpose :   Cartridges : .st2 files, and plain ones (documents/st2format.md)
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A .st2 file is a header of 256 bytes, and then up to 64 pages of 256, each of which goes where the header says. Any other file is taken
//      to be a copy of a cartridge's ROM, from 0400 (or the Visicom's, from 0800), which misses out 0800 to 0BFF, as the RAM is there.
//
//      A cartridge that starts at 0800 can only be the Visicom's, so the console becomes that. Any other makes a Visicom a Studio II.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "storage_module.h"
#include "st2_module.h"

#define COUNT_AT        (4)                                                         // 256s in the file, this header too
#define TITLE_AT        (32)
#define TABLE_AT        (64)                                                        // A byte for each : its address / 256
#define PAGE            (256)
#define USUAL_PAGE      (0x04)                                                      // The first of a cartridge's
#define VISICOM_PAGE    (0x08)
#define RAM_START       (0x08)                                                      // The pages that a plain file doesn't have
#define RAM_END         (0x0C)

static char where[FS_MAXFILENAMESIZE+1] = "",title[CART_TITLE] = "";
static uint8_t *contents = NULL;
static uint8_t *pages[256];                                                         // In that

const char *CARWhere(void) { return where; }
const char *CARTitle(void) { return title; }
bool CARIsIn(void) { return contents != NULL; }
uint8_t *CARPage(int page) { return pages[page]; }

static bool _IsST2(const uint8_t *h) { return memcmp(h,"RCA2",4) == 0; }

const char *CARCheckHeader(const uint8_t *h,int32_t fileSize,char *titleOut) {
    if (titleOut != NULL) titleOut[0] = '\0';
    if (!_IsST2(h)) return NULL;                                                    // (It is a plain one, or can be.)
    const int count = h[COUNT_AT];
    if (count < 2 || count > CART_PAGES + 1) return "bad number of pages";
    if (fileSize >= 0 && fileSize < 2 * PAGE) return "the file is too short";
    if (titleOut == NULL) return NULL;
    memcpy(titleOut,h + TITLE_AT,CART_TITLE - 1);titleOut[CART_TITLE - 1] = '\0';
    for (char *p = titleOut;*p != '\0';p++) if (*p < ' ' || *p > '~') *p = ' ';
    for (int n = strlen(titleOut);n > 0 && titleOut[n - 1] == ' ';n--) titleOut[n - 1] = '\0';
    return NULL;
}

static void _Remove(void) {
    free(contents);contents = NULL;
    memset(pages,0,sizeof(pages));
    where[0] = title[0] = '\0';
}

/**
 * @brief      Make the console one that the cartridge is for.
 *
 * @return     false if there is no ROM for it.
 */
static bool _SetConsole(bool isVisicom) {
    if (isVisicom == (MCHGetModel() == MODEL_VISICOM)) return true;
    return MCHSetModel(isVisicom ? MODEL_VISICOM : MODEL_II);
}

const char *CARInsertData(const char *name,const uint8_t *data,int32_t size) {
    char newTitle[CART_TITLE] = "",newWhere[sizeof(where)];
    if (size < PAGE) return "the file is too short";
    const char *problem = CARCheckHeader(data,size,newTitle);
    if (problem != NULL) return problem;
    const bool isST2 = _IsST2(data);
    const bool isVisicom = isST2 ? data[TABLE_AT] == VISICOM_PAGE : MCHGetModel() == MODEL_VISICOM;
    if (!isST2 && size > ((isVisicom ? 0x08 : 0x0C) * PAGE)) return "it is too long to be a cartridge";
    uint8_t *copy = calloc(1,size + PAGE);                                          // (Part of a page has zeros after it.)
    if (copy == NULL) return "there is no memory for it";
    if (!_SetConsole(isVisicom)) { free(copy);return isVisicom ? "there is no ROM for the Visicom" : "there is no ROM for the Studio II"; }
    memcpy(copy,data,size);
    snprintf(newWhere,sizeof(newWhere),"%s",name);                                  // (name may be where)
    _Remove();
    contents = copy;
    if (isST2) {
        for (int i = 0;i < data[COUNT_AT] - 1 && (i + 2) * PAGE <= size;i++) {                 // (Some say that they have more than they do.)
            const int page = data[TABLE_AT + i];
            if (page != 0 || i == 0) pages[page] = copy + CART_HEADER + i * PAGE;   // 0 is none, unless it is the first.
        }
    } else {
        for (int i = 0;i * PAGE < size;i++) {
            const int page = (isVisicom ? VISICOM_PAGE : USUAL_PAGE) + i;
            if (isVisicom || page < RAM_START || page >= RAM_END) pages[page] = copy + i * PAGE;
        }
    }
    strcpy(where,newWhere);
    const char *last = strrchr(where,'/');
    snprintf(title,sizeof(title),"%.32s",(newTitle[0] != '\0') ? newTitle : (last == NULL) ? where : last + 1);
    return NULL;
}

const char *CARInsert(const char *name) {
    if (name[0] == '\0') { _Remove();return NULL; }
    const int32_t h = STGIsAvailable() ? FSOpenMode((char *)name,FSMODE_READ) : -1;
    if (h < 0) return "can't open the file";
    const int32_t size = FSSize(h);
    const char *problem = (size < PAGE) ? "the file is too short" : (size > CART_MOST) ? "the file is too long" : NULL;
    uint8_t *data = (problem == NULL) ? malloc(size) : NULL;
    if (problem == NULL && data == NULL) problem = "there is no memory for it";
    if (problem == NULL && FSRead(h,data,size) != size) problem = "it can't be read";
    FSClose(h);
    if (problem == NULL) problem = CARInsertData(name,data,size);
    free(data);
    return problem;
}
