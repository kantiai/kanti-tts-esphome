#include "KantiTTS.h"
#include <cstdio>
#include <cassert>
#include <cstring>
#include <string>
#include <vector>
extern "C" int reference(const char *, uint32_t, void (*)(const int16_t *, int, void *), void *);
static std::vector<int16_t> expected;
static void save(const int16_t *p, int n, void *) { expected.insert(expected.end(), p, p+n); }
static int reject(const int16_t *, size_t, void *) { return 1; }
struct Audio {
    size_t pos = 0;
    bool write(const int16_t *p, size_t n) {
        assert(n && n <= 192 && pos+n <= expected.size());
        if (!pos) assert(KantiTTS::stream("again", reject).status == KANTI_BUSY);
        assert(!memcmp(expected.data()+pos, p, 2*n));
        pos += n;
        return true;
    }
    bool play(unsigned rate) { return rate == 24000 && pos == expected.size(); }
};
int main() {
    char s[4096];
    FILE *f = fopen("test/sentences.txt", "r"), *g = fopen("test/expected.txt","r");
    assert(f && g);
    unsigned i = 0, total = 0;
    assert(KantiTTS::stream(" \t\n", reject).status == KANTI_EMPTY);
    assert(KantiTTS::stream(nullptr, reject).status == KANTI_EMPTY);
    assert(KantiTTS::stream("hello", reject).status == KANTI_SINK_ERROR);
    int16_t tiny[2] = {1,2};
    assert(KantiTTS::say("Hi.", tiny, 1).status == KANTI_NO_SPACE && tiny[1] == 2);
    while (fgets(s, sizeof s, f)) {
        s[strcspn(s, "\r\n")] = 0;
        unsigned row, n, hash;
        assert(fscanf(g, "%u%u%u", &row, &n, &hash) == 3 && row == ++i);
        expected.clear();
        assert(reference(s,KANTI_SEED,save,nullptr)==(int)n);
        uint32_t h = 2166136261u;
        for (uint16_t x : expected) {
            h = (h ^ (x & 255)) * 16777619u;
            h = (h ^ (x >> 8)) * 16777619u;
        }
        assert(h == hash);
        Audio a;
        auto r = KantiTTS::speak(s,a);
        assert(r.status == KANTI_OK && r.count == n);
        total += n;
    }
    assert(i == 50 && !ferror(f));
    expected.clear();
    reference("Test.",123,save,nullptr);
    std::vector<int16_t> buf(expected.size());
    assert(KantiTTS::say("Test.",buf.data(),buf.size(),123).status == KANTI_OK && buf == expected);
    std::string long_text;
    for (int k=0;k<100;k++) long_text += "Hello. ";
    auto r = KantiTTS::stream(long_text.c_str(), [](const int16_t *,size_t,void *){ return 0; });
    assert(r.status == KANTI_OK && r.count > 512000);
    printf("%u/50 lines, %u samples equal, 0 failures. Seed, long text, reentry and errors passed.\n",i,total);
}
