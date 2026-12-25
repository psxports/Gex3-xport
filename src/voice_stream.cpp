#include "psx.h"
#include "xport.h"
#include "psx_spu.h"
#include "game_functions.h"
#include "level_selection.h"
#include "archive_directory.h"
#include "archive_queue.h"
#include "voice_stream.h"

static const uint16 g3_voice_row_offsets[294] = {
    0x0000, 0x000c, 0x0028, 0x002e, 0x0032, 0x0038, 0x0040, 0x0046, 0x004c, 0x0054, 0x0058, 0x005e,
    0x0064, 0x0068, 0x0070, 0x0078, 0x007a, 0x007c, 0x007e, 0x0080, 0x0082, 0x0084, 0x0086, 0x0088,
    0x008a, 0x008c, 0x008e, 0x0090, 0x0092, 0x0094, 0x0096, 0x0098, 0x009a, 0x009c, 0x009e, 0x00a0,
    0x00a2, 0x00a4, 0x00a6, 0x00a8, 0x00aa, 0x00ac, 0x00ae, 0x00b0, 0x00b2, 0x00b4, 0x00b6, 0x00b8,
    0x00ba, 0x00bc, 0x00be, 0x00c0, 0x00c2, 0x00c4, 0x00c6, 0x00c8, 0x00ca, 0x00cc, 0x00ce, 0x00d0,
    0x00d2, 0x00d8, 0x00da, 0x00dc, 0x00de, 0x00e0, 0x00e2, 0x00e8, 0x00ec, 0x00ee, 0x00f0, 0x00f2,
    0x00f4, 0x00f6, 0x00f8, 0x00fa, 0x0100, 0x0106, 0x0110, 0x0116, 0x0118, 0x011a, 0x011c, 0x011e,
    0x0120, 0x0126, 0x012a, 0x0130, 0x0138, 0x0140, 0x014a, 0x0154, 0x0156, 0x0158, 0x015a, 0x015c,
    0x015e, 0x0160, 0x0162, 0x0172, 0x017c, 0x0184, 0x0188, 0x0190, 0x0198, 0x019c, 0x01a8, 0x01b0,
    0x01b4, 0x01ba, 0x01bc, 0x01be, 0x01c0, 0x01c2, 0x01cc, 0x01ce, 0x01d0, 0x01d2, 0x01d4, 0x01d6,
    0x01d8, 0x01da, 0x01dc, 0x01e0, 0x01e6, 0x01f4, 0x01fc, 0x01fe, 0x0200, 0x0202, 0x0208, 0x020a,
    0x020e, 0x0216, 0x0222, 0x0224, 0x0226, 0x0228, 0x022a, 0x022c, 0x022e, 0x0230, 0x0232, 0x0234,
    0x0236, 0x023c, 0x0242, 0x024c, 0x0252, 0x0254, 0x0256, 0x0258, 0x025a, 0x025c, 0x0260, 0x0262,
    0x0266, 0x026e, 0x0272, 0x0274, 0x0276, 0x0278, 0x027a, 0x027e, 0x0282, 0x028a, 0x0290, 0x029a,
    0x02a2, 0x02aa, 0x02ac, 0x02ae, 0x02b0, 0x02b2, 0x02ba, 0x02c2, 0x02c4, 0x02c6, 0x02c8, 0x02ca,
    0x02cc, 0x02ce, 0x02d2, 0x02d8, 0x02e0, 0x02e6, 0x02ea, 0x02f0, 0x02f6, 0x02f8, 0x02fa, 0x0300,
    0x0302, 0x0304, 0x0306, 0x0308, 0x030a, 0x030c, 0x030e, 0x0310, 0x0312, 0x0314, 0x0316, 0x0318,
    0x031a, 0x0320, 0x0326, 0x0328, 0x032a, 0x032c, 0x032e, 0x0334, 0x033a, 0x0340, 0x0342, 0x0344,
    0x0346, 0x034e, 0x0354, 0x0356, 0x0358, 0x035e, 0x0366, 0x036c, 0x036e, 0x0370, 0x0372, 0x0374,
    0x0376, 0x0378, 0x0382, 0x0384, 0x0386, 0x0388, 0x038e, 0x0394, 0x039a, 0x03a0, 0x03a4, 0x03aa,
    0x03ae, 0x03b2, 0x03b6, 0x03b8, 0x03bc, 0x03be, 0x03c0, 0x03c2, 0x03c4, 0x03c8, 0x03cc, 0x03da,
    0x03de, 0x03e4, 0x03e8, 0x03ec, 0x03f0, 0x03f4, 0x03f8, 0x03fc, 0x0400, 0x0404, 0x040a, 0x040e,
    0x0412, 0x0416, 0x041a, 0x041e, 0x0422, 0x0424, 0x0426, 0x0428, 0x0432, 0x043c, 0x043e, 0x0440,
    0x0442, 0x0444, 0x0446, 0x0448, 0x044a, 0x044e, 0x0456, 0x045a, 0x0462, 0x0464, 0x0466, 0x0468,
    0x046a, 0x046c, 0x046e, 0x0470, 0x0474, 0x047a
};

static const uint16 g3_voice_initial_rows[1148] = {
    0x000a, 0x0000, 0x0007, 0x000a, 0x000f, 0x0014, 0x0019, 0x001f, 0x0029, 0x0031, 0x0038, 0x0000,
    0x001b, 0x003e, 0x0044, 0x0049, 0x0052, 0x0055, 0x005b, 0x0061, 0x0067, 0x006f, 0x0075, 0x007e,
    0x0085, 0x008c, 0x0094, 0x0099, 0x009f, 0x00a4, 0x00ae, 0x00b1, 0x00b5, 0x00b9, 0x00c1, 0x00c9,
    0x00d0, 0x00d6, 0x00de, 0x00e5, 0x0005, 0x00ea, 0x00ef, 0x00f2, 0x00f7, 0x00fa, 0x0003, 0x0101,
    0x0107, 0x0110, 0x0005, 0x0117, 0x0121, 0x012b, 0x0131, 0x013d, 0x0006, 0x0142, 0x0149, 0x0154,
    0x015f, 0x0166, 0x016e, 0x0000, 0x0005, 0x0174, 0x017f, 0x018e, 0x0199, 0x01a5, 0x0005, 0x01af,
    0x01b8, 0x01bd, 0x01c6, 0x01cb, 0x0007, 0x01d3, 0x01db, 0x01e1, 0x01e8, 0x01ed, 0x01f6, 0x01fd,
    0x0002, 0x0202, 0x0209, 0x0000, 0x0004, 0x020e, 0x0215, 0x021b, 0x0220, 0x0000, 0x0004, 0x0226,
    0x022c, 0x0231, 0x0238, 0x0000, 0x0002, 0x023f, 0x0245, 0x0000, 0x0006, 0x024c, 0x0252, 0x0259,
    0x0263, 0x026d, 0x0275, 0x0000, 0x0006, 0x027f, 0x0286, 0x028e, 0x0295, 0x029b, 0x02a0, 0x0000,
    0x0001, 0x02a6, 0x0001, 0x02b0, 0x0001, 0x02be, 0x0001, 0x02ca, 0x0001, 0x02d5, 0x0001, 0x02e1,
    0x0001, 0x02ef, 0x0001, 0x02fc, 0x0001, 0x0309, 0x0001, 0x0314, 0x0001, 0x0321, 0x0001, 0x032d,
    0x0001, 0x0339, 0x0001, 0x0343, 0x0001, 0x0350, 0x0001, 0x035e, 0x0001, 0x036b, 0x0001, 0x0371,
    0x0001, 0x037a, 0x0001, 0x0383, 0x0001, 0x038b, 0x0001, 0x0396, 0x0001, 0x03a0, 0x0001, 0x03ac,
    0x0001, 0x03b8, 0x0001, 0x03c2, 0x0001, 0x03ca, 0x0001, 0x03d5, 0x0001, 0x03e0, 0x0001, 0x03ee,
    0x0001, 0x03fb, 0x0001, 0x0408, 0x0001, 0x0415, 0x0001, 0x0422, 0x0001, 0x0430, 0x0001, 0x043e,
    0x0001, 0x044c, 0x0001, 0x045b, 0x0001, 0x0468, 0x0001, 0x0475, 0x0001, 0x0483, 0x0001, 0x048f,
    0x0001, 0x049d, 0x0001, 0x04aa, 0x0001, 0x04b7, 0x0005, 0x04c4, 0x04d0, 0x04df, 0x04e9, 0x04f2,
    0x0001, 0x04fe, 0x0001, 0x050b, 0x0001, 0x0518, 0x0001, 0x0524, 0x0001, 0x0530, 0x0004, 0x053e,
    0x0546, 0x0550, 0x055d, 0x0000, 0x0003, 0x0569, 0x0572, 0x0579, 0x0001, 0x0580, 0x0001, 0x058b,
    0x0001, 0x0596, 0x0001, 0x05a1, 0x0001, 0x05ab, 0x0001, 0x05b7, 0x0001, 0x05c3, 0x0005, 0x05d0,
    0x05d9, 0x05e3, 0x05f0, 0x05ff, 0x0005, 0x0608, 0x060f, 0x0618, 0x0621, 0x062b, 0x0008, 0x0638,
    0x0645, 0x0656, 0x0666, 0x0676, 0x0681, 0x068c, 0x069b, 0x0000, 0x0005, 0x06a4, 0x06b1, 0x06bc,
    0x06c7, 0x06d4, 0x0001, 0x06e0, 0x0001, 0x06ea, 0x0001, 0x06f6, 0x0001, 0x0701, 0x0001, 0x070e,
    0x0005, 0x071b, 0x0728, 0x072f, 0x073a, 0x0745, 0x0003, 0x074d, 0x0756, 0x075f, 0x0005, 0x0767,
    0x0775, 0x077f, 0x0788, 0x0792, 0x0006, 0x079b, 0x07a4, 0x07b1, 0x07b8, 0x07c4, 0x07ca, 0x0000,
    0x0007, 0x07d0, 0x07de, 0x07eb, 0x07f8, 0x0802, 0x080a, 0x0816, 0x0009, 0x081f, 0x082c, 0x083b,
    0x0847, 0x0851, 0x085e, 0x086a, 0x087b, 0x0886, 0x0009, 0x088b, 0x0895, 0x089e, 0x08a8, 0x08b0,
    0x08be, 0x08cb, 0x08d8, 0x08e6, 0x0001, 0x08f3, 0x0001, 0x08ff, 0x0001, 0x090b, 0x0001, 0x0916,
    0x0001, 0x0923, 0x0001, 0x092f, 0x0001, 0x093b, 0x000f, 0x0947, 0x0950, 0x0959, 0x0963, 0x096d,
    0x0979, 0x0980, 0x098b, 0x0995, 0x099d, 0x09a7, 0x09b1, 0x09bb, 0x09c2, 0x09d1, 0x0009, 0x09da,
    0x09e2, 0x09ea, 0x09f0, 0x09f6, 0x09fc, 0x0a01, 0x0a0a, 0x0a11, 0x0006, 0x0a1e, 0x0a29, 0x0a37,
    0x0a40, 0x0a49, 0x0a4f, 0x0000, 0x0002, 0x0a5b, 0x0a65, 0x0000, 0x0006, 0x0a6d, 0x0a7a, 0x0a85,
    0x0a90, 0x0a99, 0x0aa5, 0x0000, 0x0006, 0x0ab0, 0x0abb, 0x0ac5, 0x0ad1, 0x0ae5, 0x0af8, 0x0000,
    0x0002, 0x0b05, 0x0b10, 0x0000, 0x000b, 0x0b1d, 0x0b27, 0x0b32, 0x0b39, 0x0b44, 0x0b52, 0x0b5e,
    0x0b68, 0x0b74, 0x0b82, 0x0b8e, 0x0006, 0x0b97, 0x0ba4, 0x0bb1, 0x0bbe, 0x0bc8, 0x0bd3, 0x0000,
    0x0003, 0x0bdc, 0x0be3, 0x0bef, 0x0005, 0x0bfc, 0x0c08, 0x0c14, 0x0c1d, 0x0c27, 0x0001, 0x0c30,
    0x0001, 0x0c3e, 0x0001, 0x0c4a, 0x0001, 0x0c57, 0x0009, 0x0c63, 0x0c6c, 0x0c76, 0x0c80, 0x0c8d,
    0x0c9a, 0x0ca9, 0x0cb3, 0x0cbe, 0x0001, 0x0ccd, 0x0001, 0x0cda, 0x0001, 0x0ce4, 0x0001, 0x0cf0,
    0x0001, 0x0cfc, 0x0001, 0x0d09, 0x0001, 0x0d16, 0x0001, 0x0d24, 0x0003, 0x0d2e, 0x0d39, 0x0d46,
    0x0005, 0x0d51, 0x0d59, 0x0d5d, 0x0d63, 0x0d6e, 0x000c, 0x0d77, 0x0d84, 0x0d8f, 0x0d9b, 0x0daa,
    0x0db9, 0x0dc8, 0x0dd3, 0x0de2, 0x0df1, 0x0dfe, 0x0e06, 0x0000, 0x0006, 0x0e12, 0x0e1a, 0x0e27,
    0x0e31, 0x0e38, 0x0e40, 0x0000, 0x0001, 0x0e51, 0x0001, 0x0e5e, 0x0001, 0x0e69, 0x0004, 0x0e76,
    0x0e7d, 0x0e86, 0x0e8f, 0x0000, 0x0001, 0x0e98, 0x0002, 0x0eae, 0x0ebb, 0x0000, 0x0007, 0x0ec6,
    0x0ece, 0x0ed9, 0x0ee0, 0x0eef, 0x0efb, 0x0f0c, 0x000b, 0x0f1a, 0x0f22, 0x0f2c, 0x0f34, 0x0f3c,
    0x0f45, 0x0f4f, 0x0f5a, 0x0f67, 0x0f73, 0x0f81, 0x0001, 0x0f8c, 0x0001, 0x0f9a, 0x0001, 0x0fa5,
    0x0001, 0x0fb1, 0x0001, 0x0fbc, 0x0001, 0x0fc8, 0x0001, 0x0fd3, 0x0001, 0x0fe0, 0x0001, 0x0feb,
    0x0001, 0x0ff8, 0x0004, 0x1004, 0x1012, 0x1021, 0x1029, 0x0000, 0x0004, 0x1033, 0x1039, 0x103f,
    0x104a, 0x0000, 0x0009, 0x1052, 0x1060, 0x106a, 0x1071, 0x1076, 0x1086, 0x108f, 0x109b, 0x10a1,
    0x0004, 0x10ac, 0x10b7, 0x10c5, 0x10d0, 0x0000, 0x0001, 0x10da, 0x0001, 0x10e6, 0x0001, 0x10f2,
    0x0001, 0x10ff, 0x0001, 0x110c, 0x0003, 0x1119, 0x1122, 0x112b, 0x0000, 0x0000, 0x0003, 0x113c,
    0x1147, 0x1152, 0x0007, 0x115d, 0x116a, 0x1177, 0x1185, 0x1193, 0x119f, 0x11ab, 0x0002, 0x11b4,
    0x11c5, 0x0000, 0x0001, 0x11d6, 0x0001, 0x11e1, 0x0001, 0x11eb, 0x0001, 0x11f8, 0x0003, 0x1203,
    0x1210, 0x1219, 0x0002, 0x1225, 0x1230, 0x0000, 0x0006, 0x123a, 0x1243, 0x124c, 0x1255, 0x1264,
    0x1270, 0x0000, 0x0005, 0x127d, 0x1288, 0x1292, 0x1299, 0x12a7, 0x0008, 0x12af, 0x12be, 0x12cb,
    0x12d5, 0x12e5, 0x12f2, 0x12fd, 0x1309, 0x0000, 0x0007, 0x131c, 0x1327, 0x1335, 0x1341, 0x134e,
    0x1355, 0x1362, 0x0007, 0x136b, 0x1378, 0x1385, 0x1389, 0x1394, 0x13af, 0x13bb, 0x0001, 0x13c5,
    0x0001, 0x13d2, 0x0001, 0x13df, 0x0001, 0x13eb, 0x0007, 0x13f8, 0x1403, 0x1411, 0x1420, 0x1427,
    0x1430, 0x143b, 0x0006, 0x1443, 0x1450, 0x145e, 0x146b, 0x1478, 0x1483, 0x0000, 0x0001, 0x1492,
    0x0001, 0x149e, 0x0001, 0x14aa, 0x0001, 0x14b6, 0x0001, 0x14c3, 0x0001, 0x14d1, 0x0002, 0x14de,
    0x14e7, 0x0000, 0x0005, 0x14f2, 0x14fb, 0x1504, 0x150c, 0x1516, 0x0006, 0x1521, 0x1528, 0x1535,
    0x153e, 0x1549, 0x1553, 0x0000, 0x0004, 0x155c, 0x1564, 0x1571, 0x157e, 0x0000, 0x0002, 0x158a,
    0x1593, 0x0000, 0x0005, 0x15a1, 0x15ae, 0x15b7, 0x15c4, 0x15ce, 0x0005, 0x15d8, 0x15e5, 0x15ee,
    0x15f7, 0x15fe, 0x0001, 0x1609, 0x0001, 0x1616, 0x0004, 0x1622, 0x162a, 0x1632, 0x1637, 0x0000,
    0x0001, 0x163e, 0x0001, 0x164a, 0x0001, 0x1656, 0x0001, 0x1664, 0x0001, 0x1670, 0x0001, 0x1679,
    0x0001, 0x1683, 0x0001, 0x168d, 0x0001, 0x1698, 0x0001, 0x16a3, 0x0001, 0x16ad, 0x0001, 0x16b8,
    0x0001, 0x16c5, 0x0005, 0x16d3, 0x16dc, 0x16e9, 0x16f6, 0x16ff, 0x0004, 0x1706, 0x1713, 0x1726,
    0x172d, 0x0000, 0x0001, 0x1738, 0x0001, 0x1744, 0x0001, 0x174f, 0x0001, 0x175b, 0x0004, 0x1768,
    0x1774, 0x177e, 0x178c, 0x0000, 0x0004, 0x1793, 0x1799, 0x17a1, 0x17ad, 0x0000, 0x0004, 0x17ba,
    0x17c2, 0x17ca, 0x17d4, 0x0000, 0x0001, 0x17dd, 0x0001, 0x17e8, 0x0001, 0x17f4, 0x0007, 0x1801,
    0x1808, 0x1810, 0x181d, 0x1824, 0x182c, 0x1834, 0x0004, 0x183b, 0x1848, 0x1852, 0x185c, 0x0000,
    0x0001, 0x1862, 0x0001, 0x1870, 0x0005, 0x187b, 0x1882, 0x1889, 0x1895, 0x18a0, 0x0007, 0x18a9,
    0x18b3, 0x18bd, 0x18c4, 0x18cd, 0x18d7, 0x18e1, 0x0005, 0x18eb, 0x18f1, 0x18f8, 0x1906, 0x1911,
    0x0001, 0x191c, 0x0001, 0x1929, 0x0001, 0x1933, 0x0001, 0x193f, 0x0001, 0x194b, 0x0001, 0x1958,
    0x0008, 0x1968, 0x1971, 0x197c, 0x198a, 0x1997, 0x19a5, 0x19b6, 0x19c1, 0x0000, 0x0001, 0x19cd,
    0x0001, 0x19d9, 0x0001, 0x19e4, 0x0004, 0x19ee, 0x19ff, 0x1a0c, 0x1a1a, 0x0000, 0x0004, 0x1a2b,
    0x1a3b, 0x1a49, 0x1a57, 0x0000, 0x0004, 0x1a67, 0x1a77, 0x1a8b, 0x1a99, 0x0000, 0x0005, 0x1aa6,
    0x1ab3, 0x1ac1, 0x1ad2, 0x1ae0, 0x0003, 0x1aed, 0x1afd, 0x1b0b, 0x0004, 0x1b1f, 0x1b30, 0x1b3e,
    0x1b4f, 0x0000, 0x0002, 0x1b5d, 0x1b6f, 0x0000, 0x0002, 0x1b80, 0x1b90, 0x0000, 0x0002, 0x1ba8,
    0x1bb9, 0x0000, 0x0001, 0x1bc8, 0x0002, 0x1bd9, 0x1bec, 0x0000, 0x0001, 0x1bfb, 0x0001, 0x1c09,
    0x0001, 0x1c19, 0x0001, 0x1c29, 0x0002, 0x1c3a, 0x1c4c, 0x0000, 0x0002, 0x1c5e, 0x1c70, 0x0000,
    0x000c, 0x1c83, 0x1c91, 0x1ca3, 0x1cb2, 0x1cc1, 0x1cce, 0x1cda, 0x1ce7, 0x1cf5, 0x1d03, 0x1d10,
    0x1d20, 0x0000, 0x0002, 0x1d2c, 0x1d3a, 0x0000, 0x0004, 0x1d4a, 0x1d57, 0x1d64, 0x1d70, 0x0000,
    0x0002, 0x1d7d, 0x1d8f, 0x0000, 0x0003, 0x1da1, 0x1db1, 0x1dc6, 0x0003, 0x1dd5, 0x1de7, 0x1df6,
    0x0002, 0x1e02, 0x1e12, 0x0000, 0x0003, 0x1e25, 0x1e36, 0x1e45, 0x0002, 0x1e58, 0x1e69, 0x0000,
    0x0002, 0x1e7a, 0x1e8a, 0x0000, 0x0003, 0x1e9b, 0x1eae, 0x1eba, 0x0004, 0x1ec9, 0x1eda, 0x1ee9,
    0x1efb, 0x0000, 0x0002, 0x1f0b, 0x1f17, 0x0000, 0x0003, 0x1f26, 0x1f36, 0x1f47, 0x0002, 0x1f58,
    0x1f6a, 0x0000, 0x0003, 0x1f7b, 0x1f8a, 0x1f99, 0x0003, 0x1fac, 0x1fbe, 0x1fce, 0x0003, 0x1fdc,
    0x1fe9, 0x1ff6, 0x0001, 0x2004, 0x0001, 0x2015, 0x0001, 0x2025, 0x0008, 0x2033, 0x203e, 0x2046,
    0x2050, 0x2058, 0x2060, 0x2068, 0x2072, 0x0000, 0x0009, 0x207d, 0x2085, 0x208e, 0x2099, 0x20a1,
    0x20aa, 0x20b3, 0x20bc, 0x20c8, 0x0001, 0x20d3, 0x0001, 0x20e2, 0x0001, 0x20f3, 0x0001, 0x20f9,
    0x0001, 0x2107, 0x0001, 0x2113, 0x0001, 0x211e, 0x0003, 0x212b, 0x2132, 0x2138, 0x0006, 0x213f,
    0x2149, 0x2155, 0x215f, 0x2168, 0x2171, 0x0000, 0x0003, 0x2178, 0x2181, 0x218b, 0x0006, 0x2193,
    0x219d, 0x21a7, 0x21ae, 0x21b6, 0x21c1, 0x0000, 0x0001, 0x21cc, 0x0001, 0x21d9, 0x0001, 0x21e6,
    0x0001, 0x21f3, 0x0001, 0x21ff, 0x0001, 0x2210, 0x0001, 0x221f, 0x0002, 0x222c, 0x2236, 0x0000,
    0x0004, 0x223e, 0x2246, 0x224e, 0x2255, 0x0000, 0x0001, 0x225e
};

void G3VoiceStreamState::InitializeRows()
{
    for (uint32 index = 0; index < 1148; ++index)
        rows[index] = g3_voice_initial_rows[index];
}

uint32 G3VoiceStreamState::RowOffset(uint32 key) const
{
    return g3_voice_row_offsets[key];
}

G3VoiceStreamState voice_stream;

uint32 G3VoiceStreamState::Request(uint32 key, uint32 enabled, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800359ec, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 admitted = this->CanPlayMode((uint32)((sint32)(enabled << 16) >> 16));
    if (admitted == 0)
        return 0x800b0000;
    uint32 count = this->phase;
    if (count < 2 && this->active == 0)
    {
        this->active = (uint8)(1);
        this->StartEntry(key, 0xffffffff, frame);
        this->current_key = (uint32)(0xffffffff);
        this->mode = (uint8)(enabled);
        return 0xffffffff;
    }
    return this->QueueRequest(key, enabled, frame);
}

uint32 G3VoiceStreamState::CanPlayMode(uint32 mode)
{
    FUNCTION_MARKER(0x800352ac, "SLUS_008.06");
    sint32 signed_mode = (sint32)(mode << 16) >> 16;
    uint32 game = game_progress.game_root_address;
    if ((game_progress.main_flags & 0x80000) == 0)
        return 0;
    if ((signed_mode == 3 ? game_progress.sound.enabled_b : game_progress.sound.enabled_c) == 0)
        return 0;
    return this->pause_count == 0 ? 1 : 0;
}

uint32 G3VoiceStreamState::QueueRequest(uint32 key, uint32 mode, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80035594, "SLUS_008.06");
    sint32 node = this->pending_head;
    while (node >= 0)
    {
        if ((uint32)(sint16)this->queue[node].key == key)
            return 0x800b0000;
        node = this->queue[node].next;
    }
    node = this->free_head;
    if (node < 0)
        return 0;
    this->free_head = this->queue[node].next;
    this->queue[node].key = (uint16)key;
    this->queue[node].mode = (uint16)mode;
    this->queue[node].next = this->pending_head;
    this->pending_head = node;
    return ++this->queue_count;
}

uint32 G3VoiceStreamState::StartEntry(uint32 key, uint32 index, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003592c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    this->selected_key = (uint16)(key);
    uint32 selected = this->SelectEntry(key, index, frame);
    if (selected == 0xffffffff)
    {
        this->active = (uint8)(0);
        return 0xffffffff;
    }
    uint32 row = this->RowOffset(key);
    uint32 sector = (uint32)(sint16)this->rows[row + selected + 1] & 0xffffbfff;
    this->first_sector = sector;
    row = this->RowOffset(key);
    this->current_key = (uint32)(key);
    this->phase = (uint32)(1);
    this->selected_entry_index = row + selected + 1;
    uint32 request = archive_queue.QueueFileSectors((const uint8 *)"\\g3\\sounds\\voice\\voice.dat", sector, this->buffer, 5);
    this->archive_request_index = request;
    this->next_sector = 5;
    this->selected_voice = (uint16)(selected);
    return 5;
}

uint32 G3VoiceStreamState::SelectEntry(uint32 key, uint32 index, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80035784, "SLUS_008.06");
    uint32 row = this->RowOffset(key);
    sint32 count = (sint16)this->rows[row];
    if (count == 0)
        return 0xffffffff;
    if (index == 0xffffffff)
    {
        sint32 random = (sint32)secondary_game_random.Next();
        index = (uint32)((sint64)random % (sint64)count);
    }
    row = this->RowOffset(key);
    uint32 marked = this->rows[row + index + 1] & 0x4000;
    if (marked == 0)
        return index;
    uint32 remaining = (uint32)count - 1;
    while (remaining != 0xffffffff)
    {
        sint32 next = (sint32)(index + 1);
        index = (uint32)((sint64)next % (sint64)count);
        row = this->RowOffset(key);
        marked = this->rows[row + index + 1] & 0x4000;
        --remaining;
        if (marked == 0)
            return index;
    }
    remaining = (uint32)count - 1;
    while (remaining != 0xffffffff)
    {
        row = this->RowOffset(key);
        uint32 address = row + remaining + 1;
        uint32 value = this->rows[address];
        --remaining;
        this->rows[address] = (uint16)(value & 0xffffbfff);
    }
    return index;
}


uint32 G3VoiceStreamState::TakeRequest(uint32 key_output, uint32 mode_output, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80035648, "SLUS_008.06");
    sint32 node = this->pending_head;
    if (node < 0)
        return 0;
    sint32 previous = -1;
    while (this->queue[node].next >= 0)
    {
        previous = node;
        node = this->queue[node].next;
    }
    if (key_output != 0)
        w_u32(key_output, (uint32)(sint16)this->queue[node].key);
    if (mode_output != 0)
        w_u32(mode_output, (uint32)(sint16)this->queue[node].mode);
    if (previous < 0)
        this->pending_head = -1;
    else
        this->queue[previous].next = -1;
    this->queue[node].next = -1;
    --this->queue_count;
    return 1;
}

uint32 G3VoiceStreamState::RequestRandom(uint32 key, uint32 divisor, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800358c0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if (this->CanPlay() == 0)
        return 0x800b0000;
    uint32 result = this->phase;
    if (result != 0)
        return result;
    result = secondary_game_random.Next();
    uint32 remainder = divisor == 0 ? result : (uint32)((sint64)(sint32)result % (sint64)(sint32)divisor);
    if (remainder == 0)
        result = this->Request(key, 0, frame);
    return result;
}

uint32 G3VoiceStreamState::CanPlay(void)
{
    FUNCTION_MARKER(0x8003525c, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    if ((game_progress.main_flags & 0x80000) == 0)
        return 0;
    if (game_progress.sound.enabled_c == 0)
        return 0;
    return this->pause_count == 0 ? 1 : 0;
}

uint32 G3VoiceStreamState::Update(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80035ad4, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 frame = guest_stack - 0x28;
    if ((game_progress.system_flags & 0x20000) != 0)
    {
        static const uint8 control[] = "$\t@BN\n\t ";
        static const uint8 format[] = "voice:  sit %d voice %d";
        G3TextPrintNarrowNative(control, sizeof(control), 0x8009da1c, 0, 0, 0, frame, 0);
        uint32 key = (uint32)(sint16)this->selected_key;
        uint32 voice = (uint32)(sint16)this->selected_voice;
        G3TextPrintNarrowNative(format, sizeof(format), 0x8009da28, key, voice, 0, frame, 0);
    }
    uint32 state = this->phase;
    switch (state)
    {
    case 0:
        if (this->pause_pending != 0)
        {
            uint32 paused = this->pause_count;
            this->pause_pending = (uint8)(0);
            this->pause_count = (uint8)(paused + 1);
        }
        else
        {
            game = game_progress.game_root_address;
            if ((sint32)(sint16)game_progress.play_mode != 6 && this->TakeRequest(frame + 0x10, frame + 0x14, frame) != 0)
            {
                uint32 key = r_u32(frame + 0x10);
                uint32 mode = r_u32(frame + 0x14);
                this->Request(key, mode, frame);
            }
        }
        break;
    case 1:
    {
        archive_queue.Pump();
        uint32 request = this->archive_request_index;
        if (archive_queue.RequestStatus(request) == 0)
        {
            this->phase = (uint32)(2);
            SpuSetTransferStartAddr(0x1010);
            SpuWrite(this->buffer + 0x800, 0x2000);
        }
        break;
    }
    case 2:
        if (SpuIsTransferCompleted(0) != 0)
        {
            if (this->active != 0)
                this->StartTransferPlayback(frame);
            else
                this->phase = (uint32)(0);
        }
        break;
    case 3:
    {
        game = game_progress.game_root_address;
        uint32 now = game_progress.elapsed_fields;
        uint32 started = this->started_field;
        uint32 elapsed = now - started;
        uint32 elapsed_half = (elapsed >> 1) + 1;
        uint32 length = this->buffer[4] + 1;
        if ((sint32)elapsed_half >= (sint32)length)
        {
            uint32 voices = this->voice_mask;
            audio_state.EnqueueVoiceKey(0, voices);
            this->phase = (uint32)(4);
            break;
        }
        uint32 transfer_time = this->next_transfer_field;
        if (transfer_time < elapsed && SpuIsTransferCompleted(0) != 0)
        {
            uint32 request = this->archive_request_index;
            if (archive_queue.RequestStatus(request) == 0)
            {
                uint32 bank = this->transfer_bank;
                SpuSetTransferStartAddr((bank << 12) + 0x1010);
                bank = this->transfer_bank;
                SpuWrite(this->buffer + 0x800 + (bank << 12), 0x1000);
                bank = this->transfer_bank;
                transfer_time = this->next_transfer_field;
                this->transfer_bank = bank ^ 1;
                this->next_transfer_field = transfer_time + 39;
            }
        }
        game = game_progress.game_root_address;
        started = this->started_field;
        now = game_progress.elapsed_fields;
        uint32 read_time = this->next_read_field;
        elapsed = now - started;
        if (read_time < elapsed && SpuIsTransferCompleted(0) != 0)
        {
            uint32 request = this->archive_request_index;
            if (archive_queue.RequestStatus(request) == 0 && (sint32)this->reads_remaining > 0)
            {
                uint32 first_sector = this->first_sector;
                uint32 offset = this->next_sector;
                request = archive_queue.QueueFileSectors((const uint8 *)"\\g3\\sounds\\voice\\voice.dat", first_sector + offset, this->buffer + 0x800, 4);
                read_time = this->next_read_field;
                this->archive_request_index = request;
                offset = this->next_sector;
                this->next_read_field = read_time + 78;
                uint32 remaining = this->reads_remaining;
                this->next_sector = offset + 4;
                this->reads_remaining = remaining - 1;
            }
        }
        break;
    }
    case 4:
        if (SpuIsTransferCompleted(0) != 0)
        {
            uint32 request = this->archive_request_index;
            if (archive_queue.RequestStatus(request) == 0)
            {
                this->phase = (uint32)(0);
                this->active = (uint8)(0);
            }
        }
        break;
    default:
        break;
    }
    return archive_queue.Pump();
}

uint32 G3VoiceStreamState::StartTransferPlayback(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800353b8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 mode = this->mode;
    uint32 game = game_progress.game_root_address;
    uint32 volume = (uint16)(mode == 3 ? game_progress.sound.volume_a : game_progress.sound.volume_c);
    sint32 signed_volume = (sint32)(volume << 16) >> 16;
    if (signed_volume >= 128)
        volume = 127;
    else if (signed_volume < 0)
        volume = 0;
    uint32 gain = volume * volume;
    uint32 voices = this->voice_mask;
    if (voices == 0)
        return 0x10000;
    this->attributes.mask = 0x1ff93;
    this->attributes.pitch = 0x400;
    this->attributes.start = 0x1010;
    this->attributes.attack_mode = 1;
    this->attributes.sustain_mode = 1;
    this->attributes.voices = voices;
    this->attributes.left = (uint16)gain;
    this->attributes.right = (uint16)gain;
    this->attributes.release_mode = 3;
    this->attributes.attack = 0;
    this->attributes.decay = 0;
    this->attributes.sustain = 0;
    this->attributes.release = 0;
    this->attributes.level = 15;
    audio_state.EnqueueStreamAttributes();
    game = game_progress.game_root_address;
    uint32 entry = this->selected_entry_index;
    this->phase = (uint32)(3);
    uint32 now = game_progress.elapsed_fields;
    this->reset_value = 450;
    this->started_field = now;
    uint32 flags = this->rows[entry];
    this->rows[entry] = (uint16)(flags | 0x4000);
    voices = this->voice_mask;
    audio_state.EnqueueVoiceKey(1, voices);
    uint32 length = this->buffer[4] + 40;
    sint64 product = (sint64)(sint32)length * (sint64)(sint32)0xd20d20d3;
    uint32 high = (uint32)((uint64)product >> 32);
    uint32 combined = high + length;
    uint32 remaining = (uint32)((sint32)combined >> 5) - 1;
    this->reads_remaining = remaining;
    if ((sint32)remaining > 0)
    {
        uint32 first_sector = this->first_sector;
        uint32 offset = this->next_sector;
        uint32 request = archive_queue.QueueFileSectors((const uint8 *)"\\g3\\sounds\\voice\\voice.dat", first_sector + offset, this->buffer + 0x800, 4);
        this->archive_request_index = request;
        offset = this->next_sector;
        remaining = this->reads_remaining;
        this->next_sector = offset + 4;
        this->reads_remaining = remaining - 1;
    }
    this->next_transfer_field = 45;
    this->next_read_field = 84;
    this->transfer_bank = 0;
    return 84;
}

uint32 G3VoiceStreamState::StopVoices(void)
{
    FUNCTION_MARKER(0x8003556c, "SLUS_008.06");
    uint32 voices = this->voice_mask;
    return audio_state.EnqueueVoiceKey(0, voices);
}

uint32 G3VoiceStreamState::RequestPause(void)
{
    FUNCTION_MARKER(0x80035a80, "SLUS_008.06");
    if (this->pause_count != 0)
        return 0x800b0000;
    this->pause_pending = (uint8)(1);
    return 1;
}

uint32 G3VoiceStreamState::Resume(void)
{
    FUNCTION_MARKER(0x80035aa4, "SLUS_008.06");
    uint32 count = this->pause_count;
    if (count != 0)
    {
        --count;
        this->pause_count = (uint8)(count);
    }
    this->pause_pending = (uint8)(0);
    return count;
}


void G3VoiceStreamState::SetDefault(uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x80036144, "SLUS_008.06");
    this->default_key = (uint16)(first);
    this->default_divisor = (uint16)(second);

}

uint32 G3VoiceStreamState::ClearDefault(void)
{
    FUNCTION_MARKER(0x80036158, "SLUS_008.06");
    this->default_key = (uint16)(0xffff);
    return 0xffffffff;
}

struct AmbientVoice
{
    char name[9];
    sint32 key;
    sint32 divisor;
};

static const AmbientVoice ambient_voices[] = {
    {"feltcher", -1, -1},
    {"girly___", 75, 1800},
    {"priest__", 84, 1800},
    {"scarab__", 85, 1800},
    {"snakeb__", 86, 1800},
    {"egphon__", 87, 1800},
    {"santa___", 98, 1800},
    {"andy____", 99, 1800},
    {"andyb___", 100, 1800},
    {"andyc___", 101, 1800},
    {"ccane___", 102, 1800},
    {"chopper_", 131, 1800},
    {"cleo____", 144, 1800},
    {"lenny___", 153, 1800},
    {"lennyb__", 154, 1800},
    {"flea____", 165, 1800},
    {"al______", 166, 1800},
    {"spartan_", 182, 1800},
    {"lizrdoz_", 190, 1800}
};

static const uint32 ambient_voice_count = sizeof(ambient_voices) / sizeof(ambient_voices[0]);

static uint32 FindAmbientVoice(const uint8 *name)
{
    FUNCTION_MARKER(0x80035e14, "SLUS_008.06");
    uint32 prefix = ReadLe32(name);
    for (uint32 index = 0; index < ambient_voice_count; ++index)
    {
        const uint8 *candidate = (const uint8 *)ambient_voices[index].name;
        if (ReadLe32(candidate) == prefix && ReadLe32(candidate + 4) == ReadLe32(name + 4))
            return index;
    }
    return 0xffffffff;
}

void G3VoiceStreamState::InitializeLevelVoices(uint32 game)
{
    FUNCTION_MARKER(0x80035e80, "SLUS_008.06");
    uint32 sentinel = level_resources.Header(r_u32(game + 0x48)).resources;
    for (uint32 cursor = sentinel;; cursor += 4)
    {
        uint32 address;
        if (!level_resources.ReadEntry(cursor, sentinel, address))
            break;
        if (address != 0)
        {
            G3LevelResource *resource = level_resources.Resource(address);
            uint32 index = FindAmbientVoice(level_resources.Name(resource->name));
            resource->ambient_voice = (sint32)index > 0 ? (uint16)index : (uint16)0xffff;
        }
        sentinel = level_resources.Header(r_u32(game + 0x48)).resources;
    }
    this->default_key = (uint16)(0xffff);
    this->override_values[0] = (uint16)(0xffff);

}

uint32 G3VoiceStreamState::ClearPauseCount(void)
{
    FUNCTION_MARKER(0x80035ac8, "SLUS_008.06");
    this->pause_count = (uint8)(0);
    return 0x800b0000;
}

uint32 G3VoiceStreamState::InitializePlayback(void)
{
    FUNCTION_MARKER(0x80035348, "SLUS_008.06");
    this->voice_mask = 0;
    audio_state.EnqueueVoiceReservation(0x80035250);
    SpuSetTransferMode(0);
    this->current_key = (uint32)(0xffffffff);
    this->previous_key = (uint32)(0xffffffff);
    this->first_sector = 0xffffffff;
    this->pause_pending = (uint8)(0);
    this->pause_count = (uint8)(0);
    uint32 result = this->ResetPlayback();
    this->default_key = (uint16)(0xffff);
    this->override_values[0] = (uint16)(0xffff);
    return result;
}

uint32 G3VoiceStreamState::ResetPlayback(void)
{
    FUNCTION_MARKER(0x800356e4, "SLUS_008.06");
    this->reset_value = 450;
    this->phase = (uint32)(0);
    this->ResetQueue();
    this->active = (uint8)(0);
    this->current_key = (uint32)(0xffffffff);
    return 0;
}


uint32 G3VoiceStreamState::UpdateAmbientVoices(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80035f38, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 result = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    sint32 blocked = (sint32)(sint16)game_progress.play_mode;
    G3ActiveObjects active_objects(result);
    const uint32 &instance = active_objects.current;
    if (blocked != 0)
        return result;
    result = (uint32)(sint32)(sint16)game_progress.transition_pending;
    if (result != 0)
        return result;
    result = game_progress.transition_remaining;
    if (result != 0)
        return result;
    result = this->CanPlay();
    if (result == 0)
        return result;
    if (game_progress.current_level < 28)
    {
        bool fallback = true;
        sint32 override_key = (sint16)this->override_values[0];
        if (override_key >= 0)
        {
            sint32 count = (sint16)this->override_values[1];
            uint32 unsigned_count = this->override_values[1];
            bool request = true;
            if (count > 0)
            {
                uint32 next = unsigned_count - 1;
                this->override_values[1] = (uint16)(next);
                if ((next & 0xffff) == 0)
                {
                    this->override_values[0] = (uint16)(0xffff);
                    request = false;
                }
            }
            if (request)
            {
                uint32 key = (uint32)(sint16)this->override_values[0];
                uint32 divisor = (uint32)(sint16)this->override_values[2];
                this->RequestRandom(key, divisor, frame);
            }
            fallback = (sint16)this->override_values[1] < 1;
        }
        if (fallback)
        {
            sint32 key = (sint16)this->default_key;
            if (key >= 0)
            {
                uint32 divisor = (uint32)(sint16)this->default_divisor;
                this->RequestRandom((uint32)key, divisor, frame);
            }
            else
            {
                uint32 level = (uint8)game_progress.current_level;
                key = G3LevelVoiceKey(level);
                if (key != -1)
                {
                    uint32 divisor = (uint32)(sint32)G3LevelVoiceDivisor(level);
                    this->RequestRandom((uint32)key, divisor, frame);
                }
            }
        }
        uint32 level = game_progress.current_level;
        if (level - 11 < 5)
            this->RequestRandom(0x123, 1000, frame);
    }
    result = 0x80090000;
    while (instance != 0)
    {
        result = r_u32(instance + 0x10) & 0x200;
        if (result != 0)
        {
            result = player_lifecycle.object_address;
            if (instance != result)
            {
                result = r_u32(instance + 0x20);
                bool eligible = result == 0;
                if (!eligible)
                {
                    result = level_resources.Placement(result).flags & 2;
                    eligible = result == 0;
                }
                if (eligible)
                {
                    result = r_u32(instance + 0x1c);
                    sint32 kind = (sint16)level_resources.Resource(result)->ambient_voice;
                    result = (uint32)kind << 1;
                    if (kind > 0 && (uint32)kind < ambient_voice_count)
                    {
                        const AmbientVoice &voice = ambient_voices[kind];
                        result = this->RequestRandom((uint32)voice.key, (uint32)voice.divisor, frame);
                    }
                }
            }
        }
        active_objects.Advance();
    }
    return result;
}

uint32 G3VoiceStreamState::ApplyVoiceAttributes()
{
    FUNCTION_MARKER(0x8004cc40, "SLUS_008.06");
    uint32 voice = 0;
    uint32 bit = 1;
    uint32 mask = attributes.voices;
    do
    {
        if ((bit & mask) != 0)
            break;
        ++voice;
        bit <<= 1;
    } while (voice < 0x18);
    sint16 left = (sint16)attributes.left;
    sint16 right = (sint16)attributes.right;
    SpuSetVoiceVolume((sint32)voice, left, right);
    uint32 pitch = attributes.pitch;
    SpuSetVoicePitch((sint32)voice, (uint16)pitch);
    uint32 start = attributes.start;
    SpuSetVoiceStartAddr((sint32)voice, start);
    uint32 adsr_1 = attributes.adsr_1;
    uint32 adsr_2 = attributes.adsr_2;
    return audio_state.SetVoiceEnvelope(voice, adsr_1, adsr_2);
}

uint32 G3VoiceStreamState::SetVoiceMask(uint32 request)
{
    FUNCTION_MARKER(0x80035250, "SLUS_008.06");
    voice_mask = request;
    return 0x800b0000;
}
