// ChiliEdit v1.10

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <windows.h>
#include <vector>

using std::vector;

typedef unsigned int U32;
static const U32 U32_MASK = 0xFFFFFFFFUL;
static const unsigned char LEGACY_XOR_KEY = 0x2F;

static const U32 KEY_SEED_X = 0xAFFE1851UL;
static const U32 KEY_SEED_Y = 0x57672143UL;
static const U32 ROUND_T[4] = {
    0x81585AA1UL,
    0x85819451UL,
    0x4787C62AUL,
    0x6B901122UL
};

static U32 Rol32(U32 value, int count)
{
    return (U32)((value << count) | (value >> (32 - count)));
}

static U32 Ror32(U32 value, int count)
{
    return (U32)((value >> count) | (value << (32 - count)));
}

static U32 NibbleSwap32(U32 value)
{
    return (U32)(((value & 0x0F0F0F0FUL) << 4) |
                 ((value & 0xF0F0F0F0UL) >> 4));
}

static void MakeRetailKey(U32 key[4])
{
    const U32 x = KEY_SEED_X;
    const U32 y = KEY_SEED_Y;

    key[0] = Rol32(y, 17) ^ Rol32(x, 13) ^ Rol32(x, 27) ^ Rol32(x, 5);
    key[1] = Rol32(y, 29) ^ Rol32(x, 18) ^ Rol32(x, 24) ^ Rol32(x, 1);
    key[2] = Rol32(y, 23) ^ Rol32(x, 15) ^ Rol32(x, 14) ^ Rol32(x, 3);
    key[3] = Rol32(y, 12) ^ Rol32(x, 11) ^ Rol32(x, 7) ^ Rol32(x, 4);
}

static U32 ReadLE32(const unsigned char* p)
{
    return ((U32)p[0]) |
           ((U32)p[1] << 8) |
           ((U32)p[2] << 16) |
           ((U32)p[3] << 24);
}

static void WriteLE32(unsigned char* p, U32 value)
{
    p[0] = (unsigned char)(value & 0xFF);
    p[1] = (unsigned char)((value >> 8) & 0xFF);
    p[2] = (unsigned char)((value >> 16) & 0xFF);
    p[3] = (unsigned char)((value >> 24) & 0xFF);
}

static void RetailDecryptBlock(const unsigned char input[16], unsigned char output[16])
{
    U32 key[4];
    U32 a, b, c, d;
    int round;

    MakeRetailKey(key);

    a = ReadLE32(input + 0) + 0x1E51FADBUL;
    b = ReadLE32(input + 4) + 0x35ECABE2UL;
    c = ReadLE32(input + 8) + 0x481757A2UL;
    d = ReadLE32(input + 12) - 0x67A8ECBFUL;

    for (round = 0; round < 16; ++round)
    {
        U32 nextA, nextB, nextC, nextD;

        nextA = Rol32(NibbleSwap32((a ^ c) + ROUND_T[0]) ^ key[0], 12);
        nextB = Rol32(NibbleSwap32((b ^ d) + ROUND_T[1]) ^ key[1], 27);
        nextC = Rol32(NibbleSwap32((a ^ b ^ c) + ROUND_T[2]) ^ key[2], 17);
        nextD = Rol32(NibbleSwap32((b ^ c ^ d) + ROUND_T[3]) ^ key[3], 3);

        a = nextA;
        b = nextB;
        c = nextC;
        d = nextD;
    }

    WriteLE32(output + 0, a ^ key[0]);
    WriteLE32(output + 4, b ^ key[1]);
    WriteLE32(output + 8, c ^ key[2]);
    WriteLE32(output + 12, d ^ key[3]);
}

static void RetailEncryptBlock(const unsigned char input[16], unsigned char output[16])
{
    U32 key[4];
    U32 a, b, c, d;
    int round;

    MakeRetailKey(key);

    a = ReadLE32(input + 0) ^ key[0];
    b = ReadLE32(input + 4) ^ key[1];
    c = ReadLE32(input + 8) ^ key[2];
    d = ReadLE32(input + 12) ^ key[3];

    for (round = 0; round < 16; ++round)
    {
        U32 q0, q1, q2, q3;
        U32 u0, u1, u2, u3;
        U32 oldA, oldB, oldC, oldD;

        q0 = Ror32(a, 12) ^ key[0];
        q1 = Ror32(b, 27) ^ key[1];
        q2 = Ror32(c, 17) ^ key[2];
        q3 = Ror32(d, 3) ^ key[3];

        u0 = NibbleSwap32(q0) - ROUND_T[0];
        u1 = NibbleSwap32(q1) - ROUND_T[1];
        u2 = NibbleSwap32(q2) - ROUND_T[2];
        u3 = NibbleSwap32(q3) - ROUND_T[3];

        oldA = u0 ^ u3 ^ u1;
        oldB = u2 ^ u0;
        oldC = u3 ^ u1;
        oldD = u1 ^ u2 ^ u0;

        a = oldA;
        b = oldB;
        c = oldC;
        d = oldD;
    }

    WriteLE32(output + 0, a - 0x1E51FADBUL);
    WriteLE32(output + 4, b - 0x35ECABE2UL);
    WriteLE32(output + 8, c - 0x481757A2UL);
    WriteLE32(output + 12, d + 0x67A8ECBFUL);
}

static bool TransformRetail(const vector<unsigned char>& input,
                            vector<unsigned char>& output,
                            bool encrypt)
{
    size_t i;
    unsigned char blockOut[16];

    if (input.empty() || (input.size() % 16) != 0)
        return false;

    output.resize(input.size());
    for (i = 0; i < input.size(); i += 16)
    {
        if (encrypt)
            RetailEncryptBlock(&input[i], blockOut);
        else
            RetailDecryptBlock(&input[i], blockOut);

        memcpy(&output[i], blockOut, 16);
    }
    return true;
}

static bool FileExists(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (f == NULL)
        return false;
    fclose(f);
    return true;
}

static bool ReadAllBytes(const char* path, vector<unsigned char>& data)
{
    FILE* f;
    long size;

    f = fopen(path, "rb");
    if (f == NULL)
        return false;

    if (fseek(f, 0, SEEK_END) != 0)
    {
        fclose(f);
        return false;
    }

    size = ftell(f);
    if (size < 0 || fseek(f, 0, SEEK_SET) != 0)
    {
        fclose(f);
        return false;
    }

    data.resize((size_t)size);
    if (size > 0 && fread(&data[0], 1, (size_t)size, f) != (size_t)size)
    {
        fclose(f);
        data.clear();
        return false;
    }

    fclose(f);
    return true;
}

static bool WriteAllBytes(const char* path, const vector<unsigned char>& data)
{
    FILE* f = fopen(path, "wb");
    size_t written = 0;

    if (f == NULL)
        return false;

    if (!data.empty())
        written = fwrite(&data[0], 1, data.size(), f);

    if (fclose(f) != 0 || written != data.size())
        return false;

    return true;
}

static void XorLegacy(vector<unsigned char>& data)
{
    size_t i;
    for (i = 0; i < data.size(); ++i)
        data[i] ^= LEGACY_XOR_KEY;
}

static bool IsUtf16Le(const vector<unsigned char>& data)
{
    return data.size() >= 2 && data[0] == 0xFF && data[1] == 0xFE;
}

static bool IsUtf16Be(const vector<unsigned char>& data)
{
    return data.size() >= 2 && data[0] == 0xFE && data[1] == 0xFF;
}

static bool ContainsUtf16Le(const vector<unsigned char>& data, const char* ascii)
{
    size_t i;
    size_t n = strlen(ascii);

    if (n == 0 || data.size() < n * 2)
        return false;

    for (i = 0; i + n * 2 <= data.size(); ++i)
    {
        size_t j;
        bool match = true;
        for (j = 0; j < n; ++j)
        {
            if (data[i + j * 2] != (unsigned char)ascii[j] || data[i + j * 2 + 1] != 0)
            {
                match = false;
                break;
            }
        }
        if (match)
            return true;
    }
    return false;
}

static bool ContainsBytes(const vector<unsigned char>& data, const char* text)
{
    size_t i;
    size_t n = strlen(text);

    if (n == 0 || data.size() < n)
        return false;

    for (i = 0; i + n <= data.size(); ++i)
    {
        if (memcmp(&data[i], text, n) == 0)
            return true;
    }
    return false;
}

static bool LooksLikeUserdataXml(const vector<unsigned char>& data)
{
    if (IsUtf16Le(data))
        return ContainsUtf16Le(data, "<userdata") && ContainsUtf16Le(data, "</userdata>");

    return ContainsBytes(data, "<userdata") && ContainsBytes(data, "</userdata>");
}

static void TrimUtf16ZeroPadding(vector<unsigned char>& data)
{
    if (!IsUtf16Le(data) || (data.size() % 2) != 0)
        return;

    while (data.size() >= 4 && data[data.size() - 1] == 0 && data[data.size() - 2] == 0)
        data.resize(data.size() - 2);
}

static bool SwapUtf16BeToLe(vector<unsigned char>& data)
{
    size_t i;
    if (!IsUtf16Be(data) || (data.size() % 2) != 0)
        return false;

    data[0] = 0xFF;
    data[1] = 0xFE;
    for (i = 2; i + 1 < data.size(); i += 2)
    {
        unsigned char t = data[i];
        data[i] = data[i + 1];
        data[i + 1] = t;
    }
    return true;
}

static bool ConvertTextToUtf16Le(vector<unsigned char>& data)
{
    int sourceLength;
    int wideLength;
    UINT codePage;
    DWORD flags;
    vector<wchar_t> wide;
    vector<unsigned char> converted;
    const char* source;

    if (IsUtf16Le(data))
        return (data.size() % 2) == 0;

    if (IsUtf16Be(data))
        return SwapUtf16BeToLe(data);

    source = data.empty() ? "" : (const char*)&data[0];
    sourceLength = (int)data.size();

    if (sourceLength >= 3 &&
        (unsigned char)source[0] == 0xEF &&
        (unsigned char)source[1] == 0xBB &&
        (unsigned char)source[2] == 0xBF)
    {
        source += 3;
        sourceLength -= 3;
    }

    codePage = CP_UTF8;
    flags = MB_ERR_INVALID_CHARS;
    wideLength = MultiByteToWideChar(codePage, flags, source, sourceLength, NULL, 0);

    if (wideLength == 0 && sourceLength > 0)
    {
        codePage = CP_ACP;
        flags = 0;
        wideLength = MultiByteToWideChar(codePage, flags, source, sourceLength, NULL, 0);
    }

    if (wideLength <= 0)
        return false;

    wide.resize((size_t)wideLength);
    if (MultiByteToWideChar(codePage, flags, source, sourceLength, &wide[0], wideLength) != wideLength)
        return false;

    converted.resize(2 + (size_t)wideLength * 2);
    converted[0] = 0xFF;
    converted[1] = 0xFE;
    memcpy(&converted[2], &wide[0], (size_t)wideLength * 2);
    data.swap(converted);
    return true;
}

static bool PrepareRetailPlaintext(vector<unsigned char>& data)
{
    size_t paddedSize;

    if (!ConvertTextToUtf16Le(data))
        return false;

    TrimUtf16ZeroPadding(data);
    if (!LooksLikeUserdataXml(data))
        return false;

    paddedSize = ((data.size() + 255) / 256) * 256;
    if (paddedSize < data.size())
        return false;
    data.resize(paddedSize, 0);

    return true;
}

static void GetOutputFileName(const char* inputPath, const char* newExt,
                              char* outPath, int maxLen)
{
    char drive[_MAX_DRIVE];
    char dir[_MAX_DIR];
    char name[_MAX_FNAME];
    char ext[_MAX_EXT];
    char temp[_MAX_FNAME + 16];
    int idx;

    (void)maxLen;
    _splitpath(inputPath, drive, dir, name, ext);
    _makepath(outPath, drive, dir, name, newExt);
    if (!FileExists(outPath))
        return;

    idx = 1;
    for (;;)
    {
        sprintf(temp, "%s_%d", name, idx);
        _makepath(outPath, drive, dir, temp, newExt);
        if (!FileExists(outPath))
            break;
        ++idx;
    }
}

static void PrintUsage(void)
{
    printf("Usage: ChiliEdit.exe [--legacy] <file.ngh|file.xml>\n\n");
    printf("  .ngh -> .xml : detect retail cipher or legacy XOR automatically\n");
    printf("  .xml -> .ngh : create retail-format save by default\n");
    printf("  --legacy      : use the old XOR 0x2F format instead\n\n");
    printf("You can also drag and drop a file onto ChiliEdit.exe or use batch files.\n");
}

int main(int argc, char* argv[])
{
    const char* inputFile = NULL;
    const char* dot;
    char inputExt[16];
    char outputFile[_MAX_PATH];
    bool forceLegacy = false;
    vector<unsigned char> input;
    vector<unsigned char> output;
    bool retailFormat = false;
    size_t i;

    SetConsoleTitleA("ChiliEdit v1.10");
    printf("ChiliEdit v1.10 (VS2003 build)\n");
    printf("Neighbours from Hell userdata.ngh converter\n\n");

    if (argc == 2)
        inputFile = argv[1];
    else if (argc == 3)
    {
        if (strcmp(argv[1], "--legacy") == 0)
        {
            forceLegacy = true;
            inputFile = argv[2];
        }
        else if (strcmp(argv[2], "--legacy") == 0)
        {
            forceLegacy = true;
            inputFile = argv[1];
        }
        else
        {
            PrintUsage();
            system("pause");
            return 1;
        }
    }
    else
    {
        PrintUsage();
        system("pause");
        return 1;
    }

    dot = strrchr(inputFile, '.');
    if (dot == NULL)
    {
        printf("Error: input file has no extension.\n");
        system("pause");
        return 1;
    }

    if (strlen(dot + 1) >= sizeof(inputExt))
    {
        printf("Error: unsupported extension.\n");
        system("pause");
        return 1;
    }

    strcpy(inputExt, dot + 1);
    for (i = 0; inputExt[i] != 0; ++i)
        inputExt[i] = (char)tolower((unsigned char)inputExt[i]);

    if (strcmp(inputExt, "ngh") == 0)
    {
        if (!ReadAllBytes(inputFile, input))
        {
            printf("Error: cannot read input file.\n");
            system("pause");
            return 1;
        }

        if (!forceLegacy)
        {
            if (TransformRetail(input, output, false))
            {
                TrimUtf16ZeroPadding(output);
                if (LooksLikeUserdataXml(output))
                    retailFormat = true;
                else
                    output.clear();
            }
        }

        if (!retailFormat)
        {
            output = input;
            XorLegacy(output);
            if (!LooksLikeUserdataXml(output))
            {
                printf("Error: file is neither a recognized retail save nor a legacy XOR save.\n");
                system("pause");
                return 1;
            }
        }

        GetOutputFileName(inputFile, "xml", outputFile, _MAX_PATH);
        if (!WriteAllBytes(outputFile, output))
        {
            printf("Error: cannot write output file.\n");
            system("pause");
            return 1;
        }

        printf("Decoded as %s format.\n", retailFormat ? "retail" : "legacy XOR");
    }
    else if (strcmp(inputExt, "xml") == 0)
    {
        if (!ReadAllBytes(inputFile, input))
        {
            printf("Error: cannot read input file.\n");
            system("pause");
            return 1;
        }

        if (forceLegacy)
        {
            output = input;
            XorLegacy(output);
            printf("Encoding as legacy XOR format.\n");
        }
        else
        {
            if (!PrepareRetailPlaintext(input))
            {
                printf("Error: XML is not valid userdata XML or cannot be converted to UTF-16LE.\n");
                system("pause");
                return 1;
            }

            if (!TransformRetail(input, output, true))
            {
                printf("Error: cannot encode retail save.\n");
                system("pause");
                return 1;
            }
            printf("Encoding as retail format.\n");
        }

        GetOutputFileName(inputFile, "ngh", outputFile, _MAX_PATH);
        if (!WriteAllBytes(outputFile, output))
        {
            printf("Error: cannot write output file.\n");
            system("pause");
            return 1;
        }
    }
    else
    {
        printf("Error: unsupported extension '%s'.\n", inputExt);
        PrintUsage();
        system("pause");
        return 1;
    }

    printf("\nDone. Output saved to:\n%s\n", outputFile);
    system("pause");
    return 0;
}
