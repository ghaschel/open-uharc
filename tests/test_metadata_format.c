/* Build with native library objects, excluding CLI objects. See
 * docs/metadata-format.md for a standalone compiler command. */
#include "metadata.h"
#include "archive_writer.h"
#include "crypto.h"
#include "crc32.h"
#include "lzp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(expr) do { if (!(expr)) { fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#expr); failures++; } } while (0)
static uint32_t get32(const uint8_t *p)
{ return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24; }
static uint64_t get64(const uint8_t *p)
{ return get32(p)|(uint64_t)get32(p+4)<<32; }
static void put32(uint8_t *p, uint32_t v)
{ p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24); }
static void put64(uint8_t *p, uint64_t v)
{ put32(p,(uint32_t)v); put32(p+4,(uint32_t)(v>>32)); }
static char *copy(const char *s)
{ size_t n=strlen(s)+1; char *p=malloc(n); if (p) memcpy(p,s,n); return p; }

static int fixture(uha_metadata *m, uint8_t **raw, size_t *length, const char *pw, int ph)
{
    static const uint8_t data[]={0,1,2,255};
    static const uint8_t payload[]={0,1,2,255,0,1,2,255};
    static const uint8_t attribute[]={0,'b','i','n',0,255,254};
    uha_member members[2]={{"app/run",data,4,1,0,0x20},
                           {"app/run-copy",data,4,1,1,0x20}};
    size_t i;
    memset(m,0,sizeof(*m));
    m->records=calloc(5,sizeof(*m->records));
    if (!m->records) return -4;
    m->count=5; m->present=1;
    for (i=0;i<5;i++) {
        m->records[i].platform=UHA_META_POSIX;
        m->records[i].member_index=UHA_META_NONE;
        m->records[i].present=UHA_META_MODE|UHA_META_MTIME|UHA_META_ATIME;
        m->records[i].mode=0755;
        m->records[i].mtime.sec=-123456789;
        m->records[i].mtime.nsec=987654321;
        m->records[i].atime.sec=INT64_MIN;
    }
    m->records[0].path=copy("app"); m->records[0].kind=UHA_META_DIRECTORY;
    m->records[1].path=copy("app/run"); m->records[1].kind=UHA_META_FILE; m->records[1].member_index=0;
    m->records[2].path=copy("app/run-copy"); m->records[2].kind=UHA_META_HARDLINK; m->records[2].member_index=1;
    m->records[2].link_target=copy("app/run");
    m->records[3].path=copy("app/current"); m->records[3].kind=UHA_META_SYMLINK;
    m->records[3].link_target=copy("../outside/../app/run");
    m->records[4].path=copy("app/empty"); m->records[4].kind=UHA_META_DIRECTORY;
    if (uha_meta_add_attribute(&m->records[1],UHA_META_POSIX,UHA_META_XATTR,"user.binary",attribute,sizeof(attribute))) return -4;
    if (uha_meta_add_attribute(&m->records[1],UHA_META_WINDOWS,UHA_META_STREAM,"extra",NULL,0)) return -4;
    uha_set_path_mode(1); uha_set_password(pw,ph);
    return uha_archive_wrap_payload(members,2,0,0,payload,sizeof(payload),raw,length);
}

static int read_extension(const uint8_t *raw, size_t length, const char *pw, uha_metadata *m)
{
    uha_header h;
    int rc=uha_parse_header(raw,length,&h);
    if (rc) return rc;
    return uha_metadata_read(raw,length,&h,pw,m);
}

static int get_entries(const uint8_t *raw, size_t length, const char *pw, uha_entrylist *entries)
{
    uha_header h;
    uint8_t *mutable_raw=malloc(length);
    int rc;
    if (!mutable_raw) return -4;
    memcpy(mutable_raw,raw,length);
    rc=uha_parse_header(mutable_raw,length,&h);
    if (!rc) rc=uha_decrypt(mutable_raw,length,&h,pw);
    if (!rc) rc=uha_read_entries(mutable_raw,length,entries);
    free(mutable_raw);
    return rc<0 ? rc : 0;
}

static void test_roundtrip(const char *pw, int ph, int sfx)
{
    uha_metadata input={0}, output={0};
    uha_entrylist entries={0};
    uint8_t *raw=NULL, *saved=NULL;
    size_t length=0, core_length, i;
    uha_header h;
    CHECK(fixture(&input,&raw,&length,pw,ph)==0);
    if (!raw) return;
    if (sfx) {
        uint8_t *prefixed=calloc(1,length+64);
        CHECK(prefixed!=NULL);
        if (!prefixed) goto done;
        memcpy(prefixed,"MZ",2); memcpy(prefixed+64,raw,length);
        free(raw); raw=prefixed; length+=64;
    }
    core_length=length;
    saved=malloc(length); CHECK(saved!=NULL);
    if (!saved) goto done;
    memcpy(saved,raw,length);
    CHECK(uha_metadata_append(&raw,&length,&input,pw)==0);
    CHECK(length>core_length+52);
    CHECK(uha_parse_header(raw,length,&h)==0);
    CHECK(h.flags & UHA_FLAG_METADATA);
    CHECK(h.file_count==2);
    CHECK(!memcmp(saved+h.data_ofs,raw+h.data_ofs,core_length-h.data_ofs));
    CHECK(read_extension(raw,length,pw,&output)==0);
    CHECK(output.present && output.count==input.count);
    if (output.count==input.count) {
        for (i=0;i<input.count;i++) {
            CHECK(!strcmp(output.records[i].path,input.records[i].path));
            CHECK(output.records[i].kind==input.records[i].kind);
            CHECK(output.records[i].member_index==input.records[i].member_index);
            CHECK(output.records[i].mtime.sec==-123456789);
            CHECK(output.records[i].mtime.nsec==987654321);
            CHECK(output.records[i].atime.sec==INT64_MIN);
        }
        CHECK(output.records[1].attribute_count==2);
        CHECK(output.records[1].attributes[0].size==7);
        CHECK(!memcmp(output.records[1].attributes[0].data,input.records[1].attributes[0].data,7));
        CHECK(output.records[1].attributes[1].size==0);
        CHECK(!strcmp(output.records[3].link_target,"../outside/../app/run"));
    }
    CHECK(get_entries(raw,length,pw,&entries)==0);
    CHECK(uha_metadata_validate(&output,&entries)==0);
    if (pw) {
        uha_metadata bad={0};
        CHECK(read_extension(raw,length,NULL,&bad)==-5);
        CHECK(read_extension(raw,length,"wrong password",&bad)!=0);
        uha_metadata_free(&bad);
    }
    if (sfx) {
        uha_metadata other={0};
        raw[20]^=1;
        CHECK(read_extension(raw,length,pw,&other)==0);
        uha_metadata_free(&other);
    }
done:
    free(raw); free(saved); uha_metadata_free(&input); uha_metadata_free(&output); uha_entrylist_free(&entries);
}

static void test_corruption(void)
{
    uha_metadata input={0}, output={0};
    uint8_t *raw=NULL,*changed;
    size_t length=0, core_length, i;
    CHECK(fixture(&input,&raw,&length,NULL,0)==0);
    if (!raw) return;
    core_length=length;
    CHECK(read_extension(raw,length,NULL,&output)==0 && !output.present);
    CHECK(uha_metadata_append(&raw,&length,&input,NULL)==0);
    changed=malloc(length+1); CHECK(changed!=NULL);
    if (!changed) goto done;
    for (i=core_length;i<length;i++) {
        memcpy(changed,raw,length); changed[i]^=1;
        CHECK(read_extension(changed,length,NULL,&output)!=0);
        uha_metadata_free(&output);
    }
    for (i=core_length;i<length;i++) {
        CHECK(read_extension(raw,i,NULL,&output)!=0);
        uha_metadata_free(&output);
    }
    memcpy(changed,raw,length); changed[39]^=1;
    CHECK(read_extension(changed,length,NULL,&output)!=0);
    memcpy(changed,raw,length); changed[length]=0;
    CHECK(read_extension(changed,length+1,NULL,&output)!=0);
    /* Validly checksummed headers still must honor format/resource limits. */
    for (i=0;i<5;i++) {
        uint8_t *ext;
        memcpy(changed,raw,length); ext=changed+core_length;
        if (i==0) put64(ext+24,(uint64_t)UHA_META_MAX_BYTES+1);
        if (i==1) put64(ext+16,UINT64_MAX);
        if (i==2) put32(ext+32,UHA_META_MAX_RECORDS+1);
        if (i==3) ext[8]=2;
        if (i==4) put32(ext+12,2);
        put32(ext+48,uha_crc32(ext,48));
        CHECK(read_extension(changed,length,NULL,&output)!=0);
        uha_metadata_free(&output);
    }
    free(changed);
done:
    free(raw); uha_metadata_free(&input); uha_metadata_free(&output);
}

/* Repack hostile plaintext with valid framing/CRCs, to reach structural checks. */
static uint8_t *replace_body(const uint8_t *raw, size_t core_length,
                             const uint8_t *body, size_t plain_length, size_t *new_length)
{
    uint8_t *packed=NULL,*result,*ext;
    size_t packed_length=0;
    if (uha_lzp_encode(body,(uint32_t)plain_length,17,NULL,0,&packed,&packed_length)) return NULL;
    *new_length=core_length+52+packed_length;
    result=malloc(*new_length);
    if (!result) { free(packed); return NULL; }
    memcpy(result,raw,core_length+52); ext=result+core_length;
    put64(ext+16,packed_length); put64(ext+24,plain_length);
    put32(ext+40,uha_crc32(body,plain_length)); put32(ext+44,uha_crc32(packed,packed_length));
    put32(ext+48,uha_crc32(ext,48)); memcpy(ext+52,packed,packed_length);
    free(packed); return result;
}

static void test_hostile_body(void)
{
    uha_metadata input={0}, output={0};
    uha_entrylist entries={0};
    uint8_t *raw=NULL,*body=NULL,*changed=NULL;
    size_t length=0,core_length,plain_length,second,i;
    CHECK(fixture(&input,&raw,&length,NULL,0)==0);
    if (!raw) return;
    core_length=length;
    CHECK(uha_metadata_append(&raw,&length,&input,NULL)==0);
    plain_length=(size_t)get64(raw+core_length+24);
    body=malloc(plain_length); changed=malloc(plain_length);
    CHECK(body && changed); if (!body || !changed) goto done;
    CHECK(uha_lzp_decode(raw+core_length+52,length-core_length-52,17,(uint32_t)plain_length,NULL,0,body,plain_length)==0);
    second=get32(body);
    CHECK(get_entries(raw,length,NULL,&entries)==0);
    for (i=0;i<10;i++) {
        uint8_t *hostile;
        size_t hostile_length=0;
        int rc;
        memcpy(changed,body,plain_length);
        if (i==0) memcpy(changed+second+92,"../evil",7);
        if (i==1) changed[second+92]=0;
        if (i==2) put32(changed+second+64,1000000000);
        if (i==3) put32(changed+second+4,999);
        if (i==4) put32(changed+second+12,256);
        if (i==5) put32(changed+second+16,99);
        if (i==6) put32(changed+second,UINT32_MAX);
        if (i==7) put32(changed+second+88,UHA_META_MAX_RECORDS+1);
        if (i==8) put32(changed+second+80,UHA_META_MAX_PATH+1);
        if (i==9) put64(changed+second+92+7+12,UINT64_MAX);
        hostile=replace_body(raw,core_length,changed,plain_length,&hostile_length);
        CHECK(hostile!=NULL); if (!hostile) continue;
        rc=read_extension(hostile,hostile_length,NULL,&output);
        if (i==5) { CHECK(rc==0); CHECK(uha_metadata_validate(&output,&entries)!=0); }
        else CHECK(rc!=0);
        free(hostile); uha_metadata_free(&output);
    }
done:
    free(raw); free(body); free(changed); uha_metadata_free(&input); uha_metadata_free(&output); uha_entrylist_free(&entries);
}

static void test_validation(void)
{
    uha_metadata m={0}; uha_entrylist entries={0};
    uint8_t *raw=NULL; size_t length=0;
    char *old;
    CHECK(fixture(&m,&raw,&length,NULL,0)==0);
    if (!raw) return;
    CHECK(get_entries(raw,length,NULL,&entries)==0);
    CHECK(uha_metadata_validate(&m,&entries)==0);
    old=m.records[1].path; m.records[1].path="wrong";
    CHECK(uha_metadata_validate(&m,&entries)!=0); m.records[1].path=old;
    m.records[1].member_index=1;
    CHECK(uha_metadata_validate(&m,&entries)!=0); m.records[1].member_index=0;
    m.count=1; CHECK(uha_metadata_validate(&m,&entries)!=0); m.count=5;
    old=m.records[4].path; m.records[4].path="app/./run";
    CHECK(uha_metadata_validate(&m,&entries)!=0); m.records[4].path=old;
    old=m.records[4].path; m.records[4].path="app/run/child";
    CHECK(uha_metadata_validate(&m,&entries)!=0); m.records[4].path=old;
    old=m.records[2].link_target; m.records[2].link_target="app/current";
    CHECK(uha_metadata_validate(&m,&entries)!=0); m.records[2].link_target=old;
    entries.items[1].crc^=1; CHECK(uha_metadata_validate(&m,&entries)!=0); entries.items[1].crc^=1;
    entries.items[1].size++; CHECK(uha_metadata_validate(&m,&entries)!=0); entries.items[1].size--;
    old=m.records[1].path; m.records[1].path="C:\\app\\run";
    CHECK(uha_metadata_validate(&m,&entries)==0); m.records[1].path=old;
    free(raw); uha_metadata_free(&m); uha_entrylist_free(&entries);
}

static void test_duplicate_attributes(void)
{
    uha_metadata input={0}, output={0};
    uha_entrylist entries={0};
    uint8_t *raw=NULL,*body=NULL,*changed=NULL,*hostile=NULL;
    size_t length=0,core_length,plain_length,second,first_attr,next_attr;
    size_t first_length,next_length,new_length,hostile_length=0;
    CHECK(fixture(&input,&raw,&length,NULL,0)==0);
    if (!raw) return;
    core_length=length;
    CHECK(uha_metadata_append(&raw,&length,&input,NULL)==0);
    plain_length=(size_t)get64(raw+core_length+24);
    body=malloc(plain_length);
    CHECK(body!=NULL); if (!body) goto done;
    CHECK(uha_lzp_decode(raw+core_length+52,length-core_length-52,17,
                        (uint32_t)plain_length,NULL,0,body,plain_length)==0);
    second=get32(body);
    first_attr=second+92+get32(body+second+80)+get32(body+second+84);
    first_length=20+get32(body+first_attr+8)+(size_t)get64(body+first_attr+12);
    next_attr=first_attr+first_length;
    next_length=20+get32(body+next_attr+8)+(size_t)get64(body+next_attr+12);
    new_length=plain_length-next_length+first_length;
    changed=malloc(new_length);
    CHECK(changed!=NULL); if (!changed) goto done;
    memcpy(changed,body,next_attr);
    memcpy(changed+next_attr,body+first_attr,first_length);
    memcpy(changed+next_attr+first_length,body+next_attr+next_length,
           plain_length-next_attr-next_length);
    put32(changed+second,(uint32_t)(get32(body+second)-next_length+first_length));
    hostile=replace_body(raw,core_length,changed,new_length,&hostile_length);
    CHECK(hostile!=NULL);
    if (hostile) CHECK(read_extension(hostile,hostile_length,NULL,&output)!=0);
    CHECK(get_entries(raw,length,NULL,&entries)==0);
    {
        const uha_meta_attribute *first=&input.records[1].attributes[0];
        CHECK(uha_meta_add_attribute(&input.records[1],first->platform,first->kind,
                                    first->name,first->data,first->size)==0);
    }
    CHECK(uha_metadata_validate(&input,&entries)!=0);
    {
        uint8_t *core=NULL,*unchanged;
        size_t core_size=0;
        uha_metadata valid={0};
        /* An unmarked core lets append reach record validation. */
        CHECK(fixture(&valid,&core,&core_size,NULL,0)==0);
        unchanged=core;
        if (core) {
            CHECK(uha_metadata_append(&core,&core_size,&input,NULL)!=0);
            CHECK(core==unchanged && core_size==core_length);
        }
        free(core); uha_metadata_free(&valid);
    }
done:
    free(raw); free(body); free(changed); free(hostile);
    uha_metadata_free(&input); uha_metadata_free(&output); uha_entrylist_free(&entries);
}

static void test_empty(void)
{
    const char *passwords[]={NULL,"directory password"};
    unsigned i;
    for (i=0;i<2;i++) {
        uha_meta_record record={0}; uha_metadata source={0}, restored={0}; uha_entrylist entries={0};
        uint8_t *raw=NULL; size_t length=0;
        record.kind=UHA_META_DIRECTORY; record.platform=UHA_META_POSIX;
        record.path="only-empty-directory"; record.member_index=UHA_META_NONE;
        source.records=&record; source.count=1; source.present=1;
        CHECK(uha_metadata_empty_core(&raw,&length,passwords[i])==0);
        CHECK(length==39);
        CHECK(uha_metadata_append(&raw,&length,&source,passwords[i])==0);
        CHECK(read_extension(raw,length,passwords[i],&restored)==0);
        CHECK(get_entries(raw,length,passwords[i],&entries)==0 && entries.count==0);
        CHECK(uha_metadata_validate(&restored,&entries)==0);
        CHECK(restored.count==1 && restored.records[0].kind==UHA_META_DIRECTORY);
        free(raw); uha_metadata_free(&restored); uha_entrylist_free(&entries);
    }
}

static void test_paths(void)
{
    static const char *bad[]={"",".","/","..","a/../b","a\\..\\b","ab:b","C:\\..\\b"};
    size_t i;
    char *p=uha_meta_relative_path("C:\\a\\.\\b//c");
    CHECK(p && !strcmp(p,"a/b/c")); free(p);
    p=uha_meta_relative_path("/a//b/"); CHECK(p && !strcmp(p,"a/b")); free(p);
    for (i=0;i<sizeof(bad)/sizeof(bad[0]);i++) {
        p=uha_meta_relative_path(bad[i]); CHECK(!p); free(p);
    }
}

int main(void)
{
    test_roundtrip(NULL,0,0);
    test_roundtrip("secret",1,0);
    test_roundtrip("secret",0,0);
    test_roundtrip("secret",0,1);
    test_corruption(); test_hostile_body(); test_validation(); test_duplicate_attributes();
    test_empty(); test_paths();
    if (!failures) puts("Metadata format: all checks passed");
    return failures ? 1 : 0;
}
