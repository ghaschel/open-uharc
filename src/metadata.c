#include "metadata.h"
#include "crc32.h"
#include "crypto.h"
#include "lzp.h"
#include "progress.h"

#include <stdlib.h>
#include <string.h>

#define META_HEADER_SIZE 52u
#define META_RECORD_SIZE 92u
#define META_ENCRYPTED 1u
#define META_PRESENT_MASK 255u
static const uint8_t meta_magic[8] = {'U','H','A','M','E','T','A',0};

static uint32_t get32(const uint8_t *p)
{ return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24; }
static uint64_t get64(const uint8_t *p)
{ return (uint64_t)get32(p) | (uint64_t)get32(p+4)<<32; }
static void put32(uint8_t *p, uint32_t v)
{ p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24); }
static void put64(uint8_t *p, uint64_t v)
{ put32(p,(uint32_t)v); put32(p+4,(uint32_t)(v>>32)); }

void uha_meta_problem(uha_meta_report *r, const char *path, const char *field,
                      const char *detail, int unsupported, int different)
{
    if (!r) return;
    if (unsupported) r->unsupported++;
    else if (different) r->different++;
    else r->failed++;
    if (r->issue) r->issue(r->context, path, field, detail);
}

static char *copy_string(const char *s, size_t n)
{
    char *p = malloc(n+1);
    if (p) { memcpy(p,s,n); p[n]=0; }
    return p;
}

int uha_meta_add_attribute(uha_meta_record *r, uint32_t platform, uint32_t kind,
                           const char *name, const void *data, size_t size)
{
    uha_meta_attribute a, *grown;
    size_t n;
    if (!r || !name || !name[0] || (size && !data) ||
        size > UHA_META_MAX_BYTES || r->attribute_count >= UHA_META_MAX_RECORDS ||
        platform < UHA_META_POSIX || platform > UHA_META_WINDOWS ||
        kind < UHA_META_XATTR || kind > UHA_META_STREAM)
        return -2;
    n = strlen(name);
    if (n > UHA_META_MAX_PATH) return -2;
    memset(&a,0,sizeof(a));
    a.name=copy_string(name,n);
    a.data=malloc(size ? size : 1);
    if (!a.name || !a.data) { free(a.name); free(a.data); return -4; }
    if (size) memcpy(a.data,data,size);
    a.size=size; a.platform=platform; a.kind=kind;
    grown=realloc(r->attributes,(r->attribute_count+1)*sizeof(*grown));
    if (!grown) { free(a.name); free(a.data); return -4; }
    r->attributes=grown;
    r->attributes[r->attribute_count++]=a;
    return 0;
}

void uha_meta_record_free(uha_meta_record *r)
{
    size_t i;
    if (!r) return;
    free(r->path); free(r->link_target);
    for (i=0;i<r->attribute_count;i++) {
        free(r->attributes[i].name); free(r->attributes[i].data);
    }
    free(r->attributes);
    memset(r,0,sizeof(*r));
}

void uha_metadata_free(uha_metadata *m)
{
    size_t i;
    if (!m) return;
    for (i=0;i<m->count;i++) uha_meta_record_free(&m->records[i]);
    free(m->records); memset(m,0,sizeof(*m));
}

char *uha_meta_relative_path(const char *path)
{
    char *result;
    size_t n, p=0, out=0;
    if (!path || !(n=strlen(path)) || n>UHA_META_MAX_PATH) return NULL;
    result=malloc(n+1);
    if (!result) return NULL;
    if (n>=2 && ((path[0]>='a' && path[0]<='z') ||
                 (path[0]>='A' && path[0]<='Z')) && path[1]==':') p=2;
    while (p<n) {
        size_t start, length;
        while (p<n && (path[p]=='/' || path[p]=='\\')) p++;
        start=p;
        while (p<n && path[p]!='/' && path[p]!='\\') {
            /* Colons could address alternate streams on Windows. */
            if (path[p]==':') { free(result); return NULL; }
            p++;
        }
        length=p-start;
        if (!length || (length==1 && path[start]=='.')) continue;
        if (length==2 && path[start]=='.' && path[start+1]=='.') {
            free(result); return NULL;
        }
        if (out) result[out++]='/';
        memcpy(result+out,path+start,length); out+=length;
    }
    if (!out) { free(result); return NULL; }
    result[out]=0;
    return result;
}

static int compare_attribute_keys(const void *left, const void *right)
{
    const uha_meta_attribute *a=*(const uha_meta_attribute * const *)left;
    const uha_meta_attribute *b=*(const uha_meta_attribute * const *)right;
    if (a->platform!=b->platform) return a->platform<b->platform ? -1 : 1;
    if (a->kind!=b->kind) return a->kind<b->kind ? -1 : 1;
    return strcmp(a->name,b->name);
}

static int valid_record(const uha_meta_record *r)
{
    size_t i;
    char *safe;
    if (!r || r->kind<UHA_META_FILE || r->kind>UHA_META_HARDLINK ||
        r->platform<UHA_META_POSIX || r->platform>UHA_META_WINDOWS ||
        (r->present & ~META_PRESENT_MASK) ||
        ((r->present & UHA_META_MODE) && (r->mode & ~07777u)) ||
        r->atime.nsec>=1000000000u || r->mtime.nsec>=1000000000u ||
        r->btime.nsec>=1000000000u ||
        r->attribute_count>UHA_META_MAX_RECORDS ||
        (r->attribute_count && !r->attributes)) return -2;
    safe=uha_meta_relative_path(r->path);
    if (!safe) return -2;
    free(safe);
    if (r->kind==UHA_META_SYMLINK || r->kind==UHA_META_HARDLINK) {
        if (!r->link_target || !r->link_target[0] ||
            strlen(r->link_target)>UHA_META_MAX_PATH) return -2;
        if (r->kind==UHA_META_HARDLINK) {
            safe=uha_meta_relative_path(r->link_target);
            if (!safe) return -2;
            free(safe);
        }
    } else if (r->link_target && r->link_target[0]) return -2;
    if ((r->present & UHA_META_LINK_DIRECTORY) && r->kind!=UHA_META_SYMLINK) return -2;
    if ((r->kind==UHA_META_FILE || r->kind==UHA_META_HARDLINK) ==
        (r->member_index==UHA_META_NONE)) return -2;
    for (i=0;i<r->attribute_count;i++) {
        const uha_meta_attribute *a=&r->attributes[i];
        if (a->platform<UHA_META_POSIX || a->platform>UHA_META_WINDOWS ||
            a->kind<UHA_META_XATTR || a->kind>UHA_META_STREAM ||
            !a->name || !a->name[0] || strlen(a->name)>UHA_META_MAX_PATH ||
            a->size>UHA_META_MAX_BYTES || (a->size && !a->data)) return -2;
    }
    if (r->attribute_count>1) {
        const uha_meta_attribute **keys=malloc(r->attribute_count*sizeof(*keys));
        int duplicate=0;
        if (!keys) return -4;
        for (i=0;i<r->attribute_count;i++) keys[i]=&r->attributes[i];
        qsort(keys,r->attribute_count,sizeof(*keys),compare_attribute_keys);
        for (i=1;i<r->attribute_count;i++) {
            if (!compare_attribute_keys(&keys[i-1],&keys[i])) { duplicate=1; break; }
        }
        free(keys);
        if (duplicate) return -2;
    }
    return 0;
}

typedef struct { char *path; const uha_meta_record *record; } path_ref;
static int compare_paths(const void *a, const void *b)
{ return strcmp(((const path_ref *)a)->path,((const path_ref *)b)->path); }
static const path_ref *find_path(const path_ref *refs, size_t count, const char *name)
{
    path_ref key;
    key.path=(char *)name; key.record=NULL;
    return bsearch(&key,refs,count,sizeof(*refs),compare_paths);
}

int uha_metadata_validate(const uha_metadata *m, const uha_entrylist *entries)
{
    path_ref *refs=NULL;
    uint8_t *covered=NULL;
    size_t i;
    int rc=-2;
    if (!m || !entries || entries->count<0) return -2;
    if (!m->present) return 0;
    if (m->count>UHA_META_MAX_RECORDS || (m->count && !m->records) ||
        (entries->count && !entries->items)) return -2;
    refs=calloc(m->count ? m->count : 1,sizeof(*refs));
    covered=calloc(entries->count ? (size_t)entries->count : 1,1);
    if (!refs || !covered) { rc=-4; goto done; }
    for (i=0;i<m->count;i++) {
        const uha_meta_record *r=&m->records[i];
        char *core_name;
        if (valid_record(r)) goto done;
        refs[i].path=uha_meta_relative_path(r->path); refs[i].record=r;
        if (!refs[i].path) { rc=-4; goto done; }
        if (r->member_index==UHA_META_NONE) continue;
        if (r->member_index>=(uint32_t)entries->count || covered[r->member_index]) goto done;
        core_name=uha_meta_relative_path(entries->items[r->member_index].name);
        if (!core_name) goto done;
        if (strcmp(core_name,refs[i].path)) { free(core_name); goto done; }
        free(core_name); covered[r->member_index]=1;
    }
    for (i=0;i<(size_t)entries->count;i++) if (!covered[i]) goto done;
    qsort(refs,m->count,sizeof(*refs),compare_paths);
    for (i=0;i<m->count;i++) {
        char *p=refs[i].path, *ancestor_name;
        const uha_meta_record *r=refs[i].record;
        if (i && !strcmp(refs[i-1].path,p)) goto done;
        ancestor_name=copy_string(p,strlen(p));
        if (!ancestor_name) { rc=-4; goto done; }
        p=ancestor_name;
        while ((p=strchr(p,'/'))!=NULL) {
            const path_ref *ancestor;
            *p=0; ancestor=find_path(refs,m->count,ancestor_name); *p='/';
            if (ancestor && ancestor->record->kind!=UHA_META_DIRECTORY) {
                free(ancestor_name); goto done;
            }
            p++;
        }
        free(ancestor_name);
        if (r->kind==UHA_META_HARDLINK) {
            const path_ref *target;
            const uha_entry *a, *b;
            char *name=uha_meta_relative_path(r->link_target);
            if (!name) goto done;
            target=find_path(refs,m->count,name); free(name);
            if (!target || target->record->kind!=UHA_META_FILE) goto done;
            a=&entries->items[r->member_index];
            b=&entries->items[target->record->member_index];
            if (!a->has_crc || !b->has_crc || a->size!=b->size || a->crc!=b->crc) goto done;
        }
    }
    rc=0;
done:
    if (refs) for (i=0;i<m->count;i++) free(refs[i].path);
    free(refs); free(covered);
    return rc;
}

typedef struct { uint8_t *data; size_t length, capacity; } writer;
static int grow(writer *w, size_t add)
{
    size_t capacity;
    uint8_t *p;
    if (add>UHA_META_MAX_BYTES-w->length) return -2;
    if (w->length+add<=w->capacity) return 0;
    capacity=w->capacity ? w->capacity : 256;
    while (capacity<w->length+add) {
        if (capacity>UHA_META_MAX_BYTES/2) { capacity=UHA_META_MAX_BYTES; break; }
        capacity*=2;
    }
    p=realloc(w->data,capacity);
    if (!p) return -4;
    w->data=p; w->capacity=capacity;
    return 0;
}
static int serialize(const uha_metadata *m, writer *w)
{
    size_t i,j;
    int rc;
    if (!m || m->count>UHA_META_MAX_RECORDS || (m->count && !m->records)) return -2;
    for (i=0;i<m->count;i++) {
        const uha_meta_record *r=&m->records[i];
        size_t start=w->length, path_len, link_len;
        uint8_t *p;
        if (valid_record(r)) return -2;
        path_len=strlen(r->path); link_len=r->link_target ? strlen(r->link_target) : 0;
        rc=grow(w,META_RECORD_SIZE+path_len+link_len);
        if (rc) return rc;
        p=w->data+w->length; memset(p,0,META_RECORD_SIZE);
        put32(p+4,r->kind); put32(p+8,r->platform); put32(p+12,r->present);
        put32(p+16,r->member_index); put32(p+20,r->mode); put32(p+24,r->uid);
        put32(p+28,r->gid); put32(p+32,r->windows_attributes); put64(p+36,r->native_flags);
        put64(p+44,(uint64_t)r->atime.sec); put32(p+52,r->atime.nsec);
        put64(p+56,(uint64_t)r->mtime.sec); put32(p+64,r->mtime.nsec);
        put64(p+68,(uint64_t)r->btime.sec); put32(p+76,r->btime.nsec);
        put32(p+80,(uint32_t)path_len); put32(p+84,(uint32_t)link_len);
        put32(p+88,(uint32_t)r->attribute_count);
        memcpy(p+META_RECORD_SIZE,r->path,path_len);
        if (link_len) memcpy(p+META_RECORD_SIZE+path_len,r->link_target,link_len);
        w->length+=META_RECORD_SIZE+path_len+link_len;
        for (j=0;j<r->attribute_count;j++) {
            const uha_meta_attribute *a=&r->attributes[j];
            size_t name_len=strlen(a->name);
            rc=grow(w,20+name_len+a->size);
            if (rc) return rc;
            p=w->data+w->length;
            put32(p,a->platform); put32(p+4,a->kind); put32(p+8,(uint32_t)name_len);
            put64(p+12,a->size); memcpy(p+20,a->name,name_len);
            if (a->size) memcpy(p+20+name_len,a->data,a->size);
            w->length+=20+name_len+a->size;
        }
        put32(w->data+start,(uint32_t)(w->length-start));
    }
    return 0;
}

static int core_end(const uha_header *h, size_t rawlen, size_t *end)
{
    uint64_t n;
    if (!h || (h->version!=4 && h->version!=6)) return -2;
    n=h->version==4 ? (uint64_t)h->attrs2_ofs+h->attrs2_packed :
                      (uint64_t)h->attrs_ofs+h->attrs_packed;
    if (n>rawlen || n<h->header_ofs || n-h->header_ofs<
        (h->version==4 ? UHA_HDR_LEN_V4 : UHA_HDR_LEN)) return -2;
    *end=(size_t)n;
    return 0;
}

static void encode_header(uint8_t *raw, const uint8_t *plain)
{
    unsigned k;
    uint32_t crc=uha_crc32(plain+4,31)&65535u;
    memcpy(raw,plain,UHA_HDR_LEN);
    for (k=0;k<31;k++) raw[4+k]=(uint8_t)(plain[4+k]^((crc+k*k)&255u));
    raw[37]=(uint8_t)crc; raw[38]=(uint8_t)(crc>>8);
}

int uha_metadata_empty_core(uint8_t **raw, size_t *rawlen, const char *pw)
{
    uint8_t plain[UHA_HDR_LEN]={0}, *p;
    if (!raw || !rawlen) return -2;
    *raw=NULL; *rawlen=0;
    p=malloc(UHA_HDR_LEN);
    if (!p) return -4;
    memcpy(plain,"UHA\6",4);
    if (pw && pw[0]) plain[8]=UHA_FLAG_PW_DATA|UHA_FLAG_PW_HDR;
    encode_header(p,plain); *raw=p; *rawlen=UHA_HDR_LEN;
    return 0;
}

int uha_metadata_append(uint8_t **raw, size_t *rawlen, const uha_metadata *m, const char *pw)
{
    uha_header h;
    writer body={0};
    uint8_t header[UHA_HDR_LEN], plain_header[UHA_HDR_LEN], *packed=NULL, *result=NULL, *ext;
    size_t end, packed_len=0, total;
    uint32_t core_crc, state;
    unsigned k;
    int rc, encrypted=pw && pw[0];
    if (!raw || !rawlen || !*raw || !m) return -2;
    rc=uha_parse_header(*raw,*rawlen,&h);
    if (rc || h.version!=6 || (h.flags & UHA_FLAG_METADATA)) return -2;
    if (core_end(&h,*rawlen,&end) || end!=*rawlen) return -2;
    if (!!uha_needs_password(&h)!=!!encrypted) return encrypted ? -2 : -5;
    rc=serialize(m,&body);
    if (rc) goto done;
    if (body.length) {
        uha_progress_pause();
        rc=uha_lzp_encode(body.data,(uint32_t)body.length,17,NULL,0,&packed,&packed_len);
        uha_progress_resume();
        if (rc) goto done;
    }
    if (packed_len>UHA_META_MAX_BYTES || end>SIZE_MAX-META_HEADER_SIZE-packed_len) { rc=-2; goto done; }
    memcpy(plain_header,*raw+h.header_ofs,UHA_HDR_LEN);
    for (k=0;k<31;k++) plain_header[4+k]^=(uint8_t)((plain_header[37]+k*k)&255u);
    plain_header[8]|=UHA_FLAG_METADATA;
    encode_header(header,plain_header);
    state=uha_crc32_update(0xffffffffu,header,UHA_HDR_LEN);
    state=uha_crc32_update(state,*raw+h.header_ofs+UHA_HDR_LEN,end-h.header_ofs-UHA_HDR_LEN);
    core_crc=state^0xffffffffu;
    if (encrypted) { rc=uha_metadata_crypt(packed,packed_len,pw,core_crc); if (rc) goto done; }
    total=end+META_HEADER_SIZE+packed_len;
    result=malloc(total);
    if (!result) { rc=-4; goto done; }
    memcpy(result,*raw,end); memcpy(result+h.header_ofs,header,UHA_HDR_LEN);
    ext=result+end; memset(ext,0,META_HEADER_SIZE);
    memcpy(ext,meta_magic,8); ext[8]=1; ext[10]=META_HEADER_SIZE;
    put32(ext+12,encrypted ? META_ENCRYPTED : 0); put64(ext+16,packed_len);
    put64(ext+24,body.length); put32(ext+32,(uint32_t)m->count); put32(ext+36,core_crc);
    put32(ext+40,uha_crc32(body.data,body.length)); put32(ext+44,uha_crc32(packed,packed_len));
    put32(ext+48,uha_crc32(ext,48));
    if (packed_len) memcpy(ext+META_HEADER_SIZE,packed,packed_len);
    free(*raw); *raw=result; *rawlen=total; result=NULL; rc=0;
done:
    free(body.data); free(packed); free(result);
    return rc;
}

/* Decode signed two's-complement seconds without implementation-defined casts. */
static int64_t get_seconds(const uint8_t *p)
{
    uint64_t n=get64(p);
    return n<=INT64_MAX ? (int64_t)n : -1-(int64_t)(UINT64_MAX-n);
}

static int parse_body(const uint8_t *body, size_t length, uint32_t count, uha_metadata *m)
{
    size_t offset=0, i,j;
    m->records=calloc(count ? count : 1,sizeof(*m->records));
    if (!m->records) return -4;
    m->count=count;
    for (i=0;i<count;i++) {
        uha_meta_record *r=&m->records[i];
        const uint8_t *p;
        size_t end, cursor;
        uint32_t size, path_len, link_len, attrs;
        if (length-offset<META_RECORD_SIZE) return -2;
        p=body+offset; size=get32(p);
        if (size<META_RECORD_SIZE || size>length-offset) return -2;
        end=offset+size; cursor=offset+META_RECORD_SIZE;
        r->kind=get32(p+4); r->platform=get32(p+8); r->present=get32(p+12);
        r->member_index=get32(p+16); r->mode=get32(p+20); r->uid=get32(p+24);
        r->gid=get32(p+28); r->windows_attributes=get32(p+32); r->native_flags=get64(p+36);
        r->atime.sec=get_seconds(p+44); r->atime.nsec=get32(p+52);
        r->mtime.sec=get_seconds(p+56); r->mtime.nsec=get32(p+64);
        r->btime.sec=get_seconds(p+68); r->btime.nsec=get32(p+76);
        path_len=get32(p+80); link_len=get32(p+84); attrs=get32(p+88);
        if (!path_len || path_len>UHA_META_MAX_PATH || link_len>UHA_META_MAX_PATH ||
            attrs>UHA_META_MAX_RECORDS || (uint64_t)path_len+link_len>end-cursor) return -2;
        if (memchr(body+cursor,0,path_len+link_len)) return -2;
        r->path=copy_string((const char *)body+cursor,path_len); cursor+=path_len;
        if (!r->path) return -4;
        if (link_len) {
            r->link_target=copy_string((const char *)body+cursor,link_len);
            if (!r->link_target) return -4;
            cursor+=link_len;
        }
        if ((uint64_t)attrs*21u>end-cursor) return -2;
        if (attrs) {
            r->attributes=calloc(attrs,sizeof(*r->attributes));
            if (!r->attributes) return -4;
        }
        r->attribute_count=attrs;
        for (j=0;j<attrs;j++) {
            uha_meta_attribute *a=&r->attributes[j];
            uint32_t name_len;
            uint64_t data_len;
            if (end-cursor<20) return -2;
            p=body+cursor;
            a->platform=get32(p); a->kind=get32(p+4); name_len=get32(p+8); data_len=get64(p+12);
            cursor+=20;
            if (!name_len || name_len>UHA_META_MAX_PATH || data_len>UHA_META_MAX_BYTES ||
                (uint64_t)name_len+data_len>end-cursor || memchr(body+cursor,0,name_len)) return -2;
            a->name=copy_string((const char *)body+cursor,name_len); cursor+=name_len;
            a->data=malloc(data_len ? (size_t)data_len : 1);
            if (!a->name || !a->data) return -4;
            a->size=(size_t)data_len;
            if (a->size) memcpy(a->data,body+cursor,a->size);
            cursor+=a->size;
        }
        if (cursor!=end || valid_record(r)) return -2;
        offset=end;
    }
    return offset==length ? 0 : -2;
}

int uha_metadata_read(const uint8_t *raw, size_t rawlen, const uha_header *h,
                      const char *pw, uha_metadata *m)
{
    const uint8_t *ext;
    uint8_t *packed=NULL, *plain=NULL;
    size_t end;
    uint64_t stored_len, plain_len;
    uint32_t count, flags, core_crc;
    int rc=-2;
    if (!raw || !h || !m) return -2;
    memset(m,0,sizeof(*m));
    if (!(h->flags & UHA_FLAG_METADATA)) return 0;
    if (core_end(h,rawlen,&end) || rawlen-end<META_HEADER_SIZE) return -2;
    ext=raw+end;
    if (memcmp(ext,meta_magic,8) || ext[8]!=1 || ext[9] ||
        ext[10]!=META_HEADER_SIZE || ext[11] ||
        get32(ext+48)!=uha_crc32(ext,48)) return -2;
    flags=get32(ext+12); stored_len=get64(ext+16); plain_len=get64(ext+24);
    count=get32(ext+32); core_crc=get32(ext+36);
    if ((flags & ~META_ENCRYPTED) || stored_len>UHA_META_MAX_BYTES ||
        plain_len>UHA_META_MAX_BYTES || count>UHA_META_MAX_RECORDS ||
        stored_len!=rawlen-end-META_HEADER_SIZE ||
        (uint64_t)count*META_RECORD_SIZE>plain_len ||
        (!!plain_len!=!!stored_len) || (!count && plain_len) ||
        !!(flags & META_ENCRYPTED)!=!!uha_needs_password(h) ||
        core_crc!=uha_crc32(raw+h->header_ofs,end-h->header_ofs) ||
        get32(ext+44)!=uha_crc32(ext+META_HEADER_SIZE,(size_t)stored_len)) return -2;
    if ((flags & META_ENCRYPTED) && (!pw || !pw[0])) return -5;
    packed=malloc(stored_len ? (size_t)stored_len : 1);
    plain=malloc(plain_len ? (size_t)plain_len : 1);
    if (!packed || !plain) { rc=-4; goto done; }
    if (stored_len) memcpy(packed,ext+META_HEADER_SIZE,(size_t)stored_len);
    if (flags & META_ENCRYPTED) {
        rc=uha_metadata_crypt(packed,(size_t)stored_len,pw,core_crc);
        if (rc) goto done;
    }
    if (plain_len) {
        uha_progress_pause();
        rc=uha_lzp_decode(packed,(size_t)stored_len,17,(uint32_t)plain_len,NULL,0,plain,(size_t)plain_len);
        uha_progress_resume();
        if (rc) goto done;
    }
    if (uha_crc32(plain,(size_t)plain_len)!=get32(ext+40)) { rc=-2; goto done; }
    rc=parse_body(plain,(size_t)plain_len,count,m);
    if (!rc) m->present=1;
done:
    free(packed); free(plain);
    if (rc) uha_metadata_free(m);
    return rc;
}
