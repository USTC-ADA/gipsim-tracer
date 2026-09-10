// BEGIN GENERATED ENCODINGS
inline static constexpr uint8_t table_0[] = {
    255, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
};

inline static constexpr RegisterBinding table_1[] = {
    { 15, 5, table_0 },
    { 20, 5, table_0 },
};

inline static constexpr RegisterBinding table_2[] = {
    { 7, 5, table_0 },
};

inline static constexpr RegisterBinding table_5[] = {
    { 15, 5, table_0 },
};

inline static constexpr uint8_t table_21[] = {
    3, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
};

inline static constexpr RegisterBinding table_22[] = {
    { 7, 5,  table_0 },
    { 2, 5, table_21 },
};

inline static constexpr uint8_t table_27[] = {
    2,
};

inline static constexpr RegisterBinding table_28[] = {
    { 0, 0, table_27 },
};

inline static constexpr uint8_t table_31[] = {
    8, 9, 10, 11, 12, 13, 14, 15,
};

inline static constexpr RegisterBinding table_32[] = {
    { 2, 3, table_31 },
};

inline static constexpr RegisterBinding table_35[] = {
    { 7, 3, table_31 },
    { 2, 3, table_31 },
};

inline static constexpr RegisterBinding table_36[] = {
    { 7, 3, table_31 },
};

inline static constexpr uint8_t table_45[] = {
    40, 41, 42, 43, 44, 45, 46, 47,
};

inline static constexpr RegisterBinding table_46[] = {
    { 2, 3, table_45 },
};

inline static constexpr uint8_t table_49[] = {
    32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
};

inline static constexpr RegisterBinding table_50[] = {
    { 7, 5, table_49 },
};

inline static constexpr RegisterBinding table_53[] = {
    { 7, 3, table_31 },
    { 2, 3, table_45 },
};

inline static constexpr RegisterBinding table_56[] = {
    { 0, 0, table_27 },
    { 2, 5, table_49 },
};

inline static constexpr uint8_t table_61[] = {
    2, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
};

inline static constexpr RegisterBinding table_62[] = {
    { 7, 5, table_61 },
};

inline static constexpr uint8_t table_63[] = {
    1,
};

inline static constexpr RegisterBinding table_64[] = {
    { 0, 0, table_63 },
};

inline static constexpr uint8_t table_73[] = {
    255, 1, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
};

inline static constexpr RegisterBinding table_74[] = {
    { 7, 5, table_73 },
};

inline static constexpr RegisterBinding table_77[] = {
    { 2, 5, table_21 },
};

inline static constexpr RegisterBinding table_84[] = {
    { 0, 0, table_27 },
    { 2, 5,  table_0 },
};

inline static constexpr RegisterBinding table_93[] = {
    { 15, 5, table_49 },
    { 20, 5, table_49 },
};

inline static constexpr RegisterBinding table_96[] = {
    { 15, 5, table_49 },
};

inline static constexpr RegisterBinding table_111[] = {
    { 15, 5, table_49 },
    { 20, 5, table_49 },
    { 27, 5, table_49 },
};

inline static constexpr RegisterBinding table_118[] = {
    { 15, 5,  table_0 },
    { 20, 5, table_49 },
};

inline static constexpr UopTemplate uops_0[] = {
    { trace::MicroOp::Type::TRIVIAL, 10, table_1, table_2, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_1[] = {
    { Selection::Fixed, false, false, uops_0, 0 },
};

inline static constexpr UopTemplate uops_1[] = {
    { trace::MicroOp::Type::TRIVIAL, 10, table_5, table_2, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_3[] = {
    { Selection::Fixed, false, false, uops_1, 0 },
};

inline static constexpr UopTemplate uops_2[] = {
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {}, { .read_barrier = true, .write_barrier = true },       trace::MicroOp::CacheOperation::None },
    {    trace::MicroOp::Type::LOAD, 13, table_1, table_2, {},                                              {}, trace::MicroOp::CacheOperation::DataAccess },
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {}, { .read_barrier = true, .write_barrier = true },       trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_5[] = {
    { Selection::Fixed, false, true, uops_2, 0 },
};

inline static constexpr UopTemplate uops_3[] = {
    {    trace::MicroOp::Type::LOAD, 13, table_1, table_2, {},                                              {}, trace::MicroOp::CacheOperation::DataAccess },
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {}, { .read_barrier = true, .write_barrier = true },       trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_7[] = {
    { Selection::Fixed, false, true, uops_3, 0 },
};

inline static constexpr UopTemplate uops_4[] = {
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {}, { .read_barrier = true, .write_barrier = true },       trace::MicroOp::CacheOperation::None },
    {    trace::MicroOp::Type::LOAD, 13, table_1, table_2, {},                                              {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_9[] = {
    { Selection::Fixed, false, true, uops_4, 0 },
};

inline static constexpr UopTemplate uops_5[] = {
    { trace::MicroOp::Type::LOAD, 13, table_1, table_2, {}, {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_11[] = {
    { Selection::Fixed, false, true, uops_5, 0 },
};
inline static constexpr Variant descriptor_12[] = {
    { 6, 3,    { descriptor_5, true, true } },
    { 6, 2,   { descriptor_7, true, false } },
    { 6, 1,   { descriptor_9, false, true } },
    { 6, 0, { descriptor_11, false, false } },
};

inline static constexpr UopTemplate uops_6[] = {
    { trace::MicroOp::Type::TRIVIAL, 10, {}, table_2, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_14[] = {
    { Selection::Fixed, false, false, uops_6, 0 },
};

inline static constexpr UopTemplate uops_7[] = {
    { trace::MicroOp::Type::BRANCH, 10, table_1, {}, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_16[] = {
    { Selection::Fixed, true, false, uops_7, 0 },
};

inline static constexpr UopTemplate uops_8[] = {
    { trace::MicroOp::Type::TRIVIAL, 10, table_22, table_2, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_18[] = {
    { Selection::Fixed, false, false, uops_8, 0 },
};

inline static constexpr UopTemplate uops_9[] = {
    { trace::MicroOp::Type::TRIVIAL, 10, table_2, table_2, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_20[] = {
    { Selection::Fixed, false, false, uops_9, 0 },
};

inline static constexpr UopTemplate uops_10[] = {
    { trace::MicroOp::Type::TRIVIAL, 10, table_28, table_28, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_22[] = {
    { Selection::Fixed, false, false, uops_10, 0 },
};

inline static constexpr UopTemplate uops_11[] = {
    { trace::MicroOp::Type::TRIVIAL, 10, table_28, table_32, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_24[] = {
    { Selection::Fixed, false, false, uops_11, 0 },
};

inline static constexpr UopTemplate uops_12[] = {
    { trace::MicroOp::Type::TRIVIAL, 10, table_35, table_36, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_26[] = {
    { Selection::Fixed, false, false, uops_12, 0 },
};

inline static constexpr UopTemplate uops_13[] = {
    { trace::MicroOp::Type::TRIVIAL, 10, table_36, table_36, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_28[] = {
    { Selection::Fixed, false, false, uops_13, 0 },
};

inline static constexpr UopTemplate uops_14[] = {
    { trace::MicroOp::Type::BRANCH, 10, table_36, {}, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_30[] = {
    { Selection::Fixed, true, false, uops_14, 0 },
};

inline static constexpr UopTemplate uops_15[] = {
    { trace::MicroOp::Type::TRIVIAL, 15, {}, {}, {}, { .serialize_after = true, .non_speculative = true }, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_32[] = {
    { Selection::Fixed, false, false, uops_15, 0 },
};

inline static constexpr UopTemplate uops_16[] = {
    { trace::MicroOp::Type::LOAD, 4, table_36, table_46, {}, {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_34[] = {
    { Selection::Fixed, false, false, uops_16, 0 },
};

inline static constexpr UopTemplate uops_17[] = {
    { trace::MicroOp::Type::LOAD, 4, table_28, table_50, {}, {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_36[] = {
    { Selection::Fixed, false, false, uops_17, 0 },
};

inline static constexpr UopTemplate uops_18[] = {
    { trace::MicroOp::Type::STORE, 5, table_53, {}, {}, {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_38[] = {
    { Selection::Fixed, false, false, uops_18, 0 },
};

inline static constexpr UopTemplate uops_19[] = {
    { trace::MicroOp::Type::STORE, 5, table_56, {}, {}, {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_40[] = {
    { Selection::Fixed, false, false, uops_19, 0 },
};

inline static constexpr UopTemplate uops_20[] = {
    { trace::MicroOp::Type::BRANCH, 10, {}, {}, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_42[] = {
    { Selection::Fixed, true, false, uops_20, 0 },
};

inline static constexpr UopTemplate uops_21[] = {
    { trace::MicroOp::Type::BRANCH, 10, table_62, table_64, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_44[] = {
    { Selection::Fixed, true, false, uops_21, 0 },
};

inline static constexpr UopTemplate uops_22[] = {
    { trace::MicroOp::Type::BRANCH, 10, table_2, {}, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_46[] = {
    { Selection::Fixed, true, false, uops_22, 0 },
};

inline static constexpr UopTemplate uops_23[] = {
    { trace::MicroOp::Type::LOAD, 13, table_36, table_32, {}, {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_48[] = {
    { Selection::Fixed, false, false, uops_23, 0 },
};

inline static constexpr UopTemplate uops_24[] = {
    { trace::MicroOp::Type::LOAD, 13, table_28, table_2, {}, {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_50[] = {
    { Selection::Fixed, false, false, uops_24, 0 },
};

inline static constexpr UopTemplate uops_25[] = {
    { trace::MicroOp::Type::TRIVIAL, 10, {}, table_74, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_52[] = {
    { Selection::Fixed, false, false, uops_25, 0 },
};

inline static constexpr UopTemplate uops_26[] = {
    { trace::MicroOp::Type::TRIVIAL, 10, table_77, table_2, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_54[] = {
    { Selection::Fixed, false, false, uops_26, 0 },
};

inline static constexpr UopTemplate uops_27[] = {
    { trace::MicroOp::Type::TRIVIAL, 10, {}, {}, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_56[] = {
    { Selection::Fixed, false, false, uops_27, 0 },
};

inline static constexpr UopTemplate uops_28[] = {
    { trace::MicroOp::Type::STORE, 14, table_35, {}, {}, {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_58[] = {
    { Selection::Fixed, false, false, uops_28, 0 },
};

inline static constexpr UopTemplate uops_29[] = {
    { trace::MicroOp::Type::STORE, 14, table_84, {}, {}, {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_60[] = {
    { Selection::Fixed, false, false, uops_29, 0 },
};

inline static constexpr UopTemplate uops_30[] = {
    { trace::MicroOp::Type::TRIVIAL, 15, table_5, table_2, {}, { .serialize_after = true, .non_speculative = true }, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_62[] = {
    { Selection::Fixed, false, false, uops_30, 0 },
};

inline static constexpr UopTemplate uops_31[] = {
    { trace::MicroOp::Type::TRIVIAL, 15, {}, table_2, {}, { .serialize_after = true, .non_speculative = true }, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_64[] = {
    { Selection::Fixed, false, false, uops_31, 0 },
};

inline static constexpr UopTemplate uops_32[] = {
    { trace::MicroOp::Type::TRIVIAL, 11, table_1, table_2, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_66[] = {
    { Selection::Fixed, false, false, uops_32, 0 },
};

inline static constexpr UopTemplate uops_33[] = {
    { trace::MicroOp::Type::TRIVIAL, 0, table_93, table_50, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_68[] = {
    { Selection::Fixed, false, false, uops_33, 0 },
};

inline static constexpr UopTemplate uops_34[] = {
    { trace::MicroOp::Type::TRIVIAL, 6, table_96, table_2, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_70[] = {
    { Selection::Fixed, false, false, uops_34, 0 },
};

inline static constexpr UopTemplate uops_35[] = {
    { trace::MicroOp::Type::TRIVIAL, 2, table_5, table_50, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_72[] = {
    { Selection::Fixed, false, false, uops_35, 0 },
};

inline static constexpr UopTemplate uops_36[] = {
    { trace::MicroOp::Type::TRIVIAL, 2, table_96, table_50, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_74[] = {
    { Selection::Fixed, false, false, uops_36, 0 },
};

inline static constexpr UopTemplate uops_37[] = {
    { trace::MicroOp::Type::TRIVIAL, 2, table_96, table_2, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_76[] = {
    { Selection::Fixed, false, false, uops_37, 0 },
};

inline static constexpr UopTemplate uops_38[] = {
    { trace::MicroOp::Type::TRIVIAL, 3, table_93, table_50, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_78[] = {
    { Selection::Fixed, false, false, uops_38, 0 },
};

inline static constexpr UopTemplate uops_39[] = {
    { trace::MicroOp::Type::TRIVIAL, 15, {}, {}, {}, { .read_barrier = true, .write_barrier = true }, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_80[] = {
    { Selection::Fixed, false, false, uops_39, 0 },
};

inline static constexpr UopTemplate uops_40[] = {
    { trace::MicroOp::Type::TRIVIAL,
     15, {},
     {},
     {},
     { .serialize_after = true, .non_speculative = true, .squash_after = true },
     trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_82[] = {
    { Selection::Fixed, false, false, uops_40, 0 },
};

inline static constexpr UopTemplate uops_41[] = {
    { trace::MicroOp::Type::TRIVIAL, 1, table_93, table_2, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_84[] = {
    { Selection::Fixed, false, false, uops_41, 0 },
};

inline static constexpr UopTemplate uops_42[] = {
    { trace::MicroOp::Type::LOAD, 4, table_5, table_50, {}, {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_86[] = {
    { Selection::Fixed, false, false, uops_42, 0 },
};

inline static constexpr UopTemplate uops_43[] = {
    { trace::MicroOp::Type::TRIVIAL, 8, table_111, table_50, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_88[] = {
    { Selection::Fixed, false, false, uops_43, 0 },
};

inline static constexpr UopTemplate uops_44[] = {
    { trace::MicroOp::Type::TRIVIAL, 1, table_93, table_50, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_90[] = {
    { Selection::Fixed, false, false, uops_44, 0 },
};

inline static constexpr UopTemplate uops_45[] = {
    { trace::MicroOp::Type::TRIVIAL, 7, table_93, table_50, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_92[] = {
    { Selection::Fixed, false, false, uops_45, 0 },
};

inline static constexpr UopTemplate uops_46[] = {
    { trace::MicroOp::Type::STORE, 5, table_118, {}, {}, {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_94[] = {
    { Selection::Fixed, false, false, uops_46, 0 },
};

inline static constexpr UopTemplate uops_47[] = {
    { trace::MicroOp::Type::TRIVIAL, 6, table_93, table_50, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_96[] = {
    { Selection::Fixed, false, false, uops_47, 0 },
};

inline static constexpr UopTemplate uops_48[] = {
    { trace::MicroOp::Type::TRIVIAL, 9, table_96, table_50, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_98[] = {
    { Selection::Fixed, false, false, uops_48, 0 },
};

inline static constexpr UopTemplate uops_49[] = {
    { trace::MicroOp::Type::BRANCH, 10, {}, table_2, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_100[] = {
    { Selection::Fixed, true, false, uops_49, 0 },
};

inline static constexpr UopTemplate uops_50[] = {
    { trace::MicroOp::Type::BRANCH, 10, table_5, table_2, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_102[] = {
    { Selection::Fixed, true, false, uops_50, 0 },
};

inline static constexpr UopTemplate uops_51[] = {
    { trace::MicroOp::Type::LOAD, 13, table_5, table_2, {}, {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_104[] = {
    { Selection::Fixed, false, false, uops_51, 0 },
};

inline static constexpr UopTemplate uops_52[] = {
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {}, { .read_barrier = true, .write_barrier = true },       trace::MicroOp::CacheOperation::None },
    {    trace::MicroOp::Type::LOAD, 13, table_5, table_2, {},                                              {}, trace::MicroOp::CacheOperation::DataAccess },
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {}, { .read_barrier = true, .write_barrier = true },       trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_106[] = {
    { Selection::Fixed, false, false, uops_52, 0 },
};

inline static constexpr UopTemplate uops_53[] = {
    {    trace::MicroOp::Type::LOAD, 13, table_5, table_2, {},                                              {}, trace::MicroOp::CacheOperation::DataAccess },
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {}, { .read_barrier = true, .write_barrier = true },       trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_108[] = {
    { Selection::Fixed, false, false, uops_53, 0 },
};

inline static constexpr UopTemplate uops_54[] = {
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {}, { .read_barrier = true, .write_barrier = true },       trace::MicroOp::CacheOperation::None },
    {    trace::MicroOp::Type::LOAD, 13, table_5, table_2, {},                                              {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_110[] = {
    { Selection::Fixed, false, false, uops_54, 0 },
};
inline static constexpr Variant descriptor_111[] = {
    { 6, 3,   { descriptor_106, true, true } },
    { 6, 2,  { descriptor_108, true, false } },
    { 6, 1,  { descriptor_110, false, true } },
    { 6, 0, { descriptor_104, false, false } },
};

inline static constexpr UopTemplate uops_55[] = {
    { trace::MicroOp::Type::BRANCH, 10, {}, {}, {}, { .serialize_after = true, .non_speculative = true }, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_113[] = {
    { Selection::Fixed, true, false, uops_55, 0 },
};

inline static constexpr UopTemplate uops_56[] = {
    { trace::MicroOp::Type::TRIVIAL, 12, table_1, table_2, {}, {}, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_115[] = {
    { Selection::Fixed, false, false, uops_56, 0 },
};

inline static constexpr UopTemplate uops_57[] = {
    { trace::MicroOp::Type::STORE, 14, table_1, {}, {}, {}, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_117[] = {
    { Selection::Fixed, false, false, uops_57, 0 },
};

inline static constexpr UopTemplate uops_58[] = {
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {},      { .read_barrier = true, .write_barrier = true }, trace::MicroOp::CacheOperation::None },
    { trace::MicroOp::Type::TRIVIAL, 14, table_1, table_2, {}, { .serialize_after = true, .non_speculative = true }, trace::MicroOp::CacheOperation::None },
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {},      { .read_barrier = true, .write_barrier = true }, trace::MicroOp::CacheOperation::None },
};
inline static constexpr UopTemplate uops_59[] = {
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {},      { .read_barrier = true, .write_barrier = true },       trace::MicroOp::CacheOperation::None },
    {   trace::MicroOp::Type::STORE, 14, table_1, table_2, {}, { .serialize_after = true, .non_speculative = true }, trace::MicroOp::CacheOperation::DataAccess },
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {},      { .read_barrier = true, .write_barrier = true },       trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_120[] = {
    { Selection::Conditional, false, false, uops_58, 0 },
    { Selection::Conditional, false, false, uops_59, 0 },
};

inline static constexpr UopTemplate uops_60[] = {
    { trace::MicroOp::Type::TRIVIAL, 14, table_1, table_2, {}, { .serialize_after = true, .non_speculative = true }, trace::MicroOp::CacheOperation::None },
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {},      { .read_barrier = true, .write_barrier = true }, trace::MicroOp::CacheOperation::None },
};
inline static constexpr UopTemplate uops_61[] = {
    {   trace::MicroOp::Type::STORE, 14, table_1, table_2, {}, { .serialize_after = true, .non_speculative = true }, trace::MicroOp::CacheOperation::DataAccess },
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {},      { .read_barrier = true, .write_barrier = true },       trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_123[] = {
    { Selection::Conditional, false, false, uops_60, 0 },
    { Selection::Conditional, false, false, uops_61, 0 },
};

inline static constexpr UopTemplate uops_62[] = {
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {},      { .read_barrier = true, .write_barrier = true }, trace::MicroOp::CacheOperation::None },
    { trace::MicroOp::Type::TRIVIAL, 14, table_1, table_2, {}, { .serialize_after = true, .non_speculative = true }, trace::MicroOp::CacheOperation::None },
};
inline static constexpr UopTemplate uops_63[] = {
    { trace::MicroOp::Type::TRIVIAL, 15,      {},      {}, {},      { .read_barrier = true, .write_barrier = true },       trace::MicroOp::CacheOperation::None },
    {   trace::MicroOp::Type::STORE, 14, table_1, table_2, {}, { .serialize_after = true, .non_speculative = true }, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_126[] = {
    { Selection::Conditional, false, false, uops_62, 0 },
    { Selection::Conditional, false, false, uops_63, 0 },
};

inline static constexpr UopTemplate uops_64[] = {
    { trace::MicroOp::Type::TRIVIAL, 14, table_1, table_2, {}, { .serialize_after = true, .non_speculative = true }, trace::MicroOp::CacheOperation::None },
};
inline static constexpr UopTemplate uops_65[] = {
    { trace::MicroOp::Type::STORE, 14, table_1, table_2, {}, { .serialize_after = true, .non_speculative = true }, trace::MicroOp::CacheOperation::DataAccess },
};
inline static constexpr PathTemplate descriptor_129[] = {
    { Selection::Conditional, false, false, uops_64, 0 },
    { Selection::Conditional, false, false, uops_65, 0 },
};
inline static constexpr Variant descriptor_130[] = {
    { 6, 3,   { descriptor_120, true, true } },
    { 6, 2,  { descriptor_123, true, false } },
    { 6, 1,  { descriptor_126, false, true } },
    { 6, 0, { descriptor_129, false, false } },
};

inline static constexpr UopTemplate uops_66[] = {
    { trace::MicroOp::Type::TRIVIAL, 15, table_1, {}, {}, { .serialize_after = true, .non_speculative = true }, trace::MicroOp::CacheOperation::None },
};
inline static constexpr PathTemplate descriptor_132[] = {
    { Selection::Fixed, false, false, uops_66, 0 },
};
inline static constexpr EncodingRule table_157[] = {
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_3, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_3, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {     { descriptor_5, true, true },  descriptor_12, -1, 0, 0, 0, false },
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_3, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_14, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_16, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_16, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_16, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_16, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_16, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_16, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_18, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_20, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_22, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_24, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_20, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_26, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_26, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_28, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_30, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_30, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_32, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_34, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_36, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_38, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_40, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_42, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_44, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_46, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_48, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_50, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_14, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_52, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_48, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_50, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_54, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_56, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_26, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_58, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_60, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_20, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_28, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_28, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_26, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_26, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_58, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_60, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_26, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_62, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_64, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_62, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_64, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_62, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_64, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_66, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_66, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_66, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_66, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_32, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_32, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_68, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_68, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_70, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_70, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_72, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_72, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_74, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_72, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_72, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_76, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_76, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_76, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_76, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_74, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_72, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_72, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_72, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_72, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_76, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_76, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_76, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_76, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_78, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_78, false, false },             {}, -1, 0, 0, 0, false },
    {    { descriptor_80, true, true },             {}, -1, 0, 0, 0, false },
    {  { descriptor_82, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_84, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_84, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_86, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_84, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_84, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_84, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_84, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_86, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_88, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_88, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_90, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_90, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_90, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_90, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_88, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_88, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_92, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_92, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_72, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_72, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_76, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_76, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_88, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_88, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_88, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_88, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_94, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_96, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_96, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_96, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_96, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_96, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_96, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_98, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_98, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_68, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_68, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_94, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_100, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_102, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_104, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_104, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_104, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_104, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_104, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_106, true, true }, descriptor_111, -1, 0, 0, 0, false },
    {   { descriptor_106, true, true }, descriptor_111, -1, 0, 0, 0, false },
    {  { descriptor_14, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_104, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_104, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_113, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_115, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_115, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_115, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_115, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_115, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_3, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_66, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_66, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_66, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_66, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_117, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_120, true, true }, descriptor_130, -1, 0, 0, 0, false },
    {   { descriptor_120, true, true }, descriptor_130, -1, 0, 0, 0, false },
    { { descriptor_117, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_132, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_117, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_3, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_3, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_3, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_3, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_3, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_3, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_113, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_3, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_3, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    { { descriptor_117, false, false },             {}, -1, 0, 0, 0, false },
    {  { descriptor_82, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_1, false, false },             {}, -1, 0, 0, 0, false },
    {   { descriptor_3, false, false },             {}, -1, 0, 0, 0, false },
};

static const EncodingRule & rule(size_t index) { return table_157[index]; }

static const EncodingRule * match_4(uint32_t word) {
    if ((word & 0xe003u) == 0x0000u) return &rule(34);
    if ((word & 0xe003u) == 0x0002u) return &rule(60);
    return nullptr;
}

static const EncodingRule * match_6(uint32_t word) {
    if ((word & 0xf07fu) == 0x8002u) return &rule(48);
    if ((word & 0xf003u) == 0x8002u) return &rule(55);
    return nullptr;
}

static const EncodingRule * match_7(uint32_t word) {
    if ((word & 0xffffu) == 0x9002u) return &rule(41);
    if ((word & 0xf07fu) == 0x9002u) return &rule(47);
    if ((word & 0xf003u) == 0x9002u) return &rule(31);
    return nullptr;
}

static const EncodingRule * match_5(uint32_t word) { return (word & (1u << 12)) ? match_7(word) : match_6(word); }

static const EncodingRule * match_3(uint32_t word) { return (word & (1u << 15)) ? match_5(word) : match_4(word); }

static const EncodingRule * match_9(uint32_t word) {
    if ((word & 0xe003u) == 0x4000u) return &rule(53);
    if ((word & 0xe003u) == 0xc000u) return &rule(65);
    return nullptr;
}

static const EncodingRule * match_10(uint32_t word) {
    if ((word & 0xe003u) == 0x4002u) return &rule(54);
    if ((word & 0xe003u) == 0xc002u) return &rule(66);
    return nullptr;
}

static const EncodingRule * match_8(uint32_t word) { return (word & (1u << 1)) ? match_10(word) : match_9(word); }

static const EncodingRule * match_2(uint32_t word) { return (word & (1u << 14)) ? match_8(word) : match_3(word); }

static const EncodingRule * match_13(uint32_t word) {
    if ((word & 0xe003u) == 0x2000u) return &rule(42);
    if ((word & 0xe003u) == 0xa000u) return &rule(44);
    return nullptr;
}

static const EncodingRule * match_14(uint32_t word) {
    if ((word & 0xe003u) == 0x6000u) return &rule(49);
    if ((word & 0xe003u) == 0xe000u) return &rule(58);
    return nullptr;
}

static const EncodingRule * match_12(uint32_t word) { return (word & (1u << 14)) ? match_14(word) : match_13(word); }

static const EncodingRule * match_16(uint32_t word) {
    if ((word & 0xe003u) == 0x2002u) return &rule(43);
    if ((word & 0xe003u) == 0xa002u) return &rule(45);
    return nullptr;
}

static const EncodingRule * match_17(uint32_t word) {
    if ((word & 0xe003u) == 0x6002u) return &rule(50);
    if ((word & 0xe003u) == 0xe002u) return &rule(59);
    return nullptr;
}

static const EncodingRule * match_15(uint32_t word) { return (word & (1u << 14)) ? match_17(word) : match_16(word); }

static const EncodingRule * match_11(uint32_t word) { return (word & (1u << 1)) ? match_15(word) : match_12(word); }

static const EncodingRule * match_1(uint32_t word) { return (word & (1u << 13)) ? match_11(word) : match_2(word); }

static const EncodingRule * match_20(uint32_t word) {
    if ((word & 0xef83u) == 0x0001u) return &rule(56);
    if ((word & 0xe003u) == 0x0001u) return &rule(32);
    if ((word & 0xe003u) == 0x4001u) return &rule(51);
    return nullptr;
}

static const EncodingRule * match_21(uint32_t word) {
    if ((word & 0xef83u) == 0x6101u) return &rule(33);
    if ((word & 0xe003u) == 0x2001u) return &rule(35);
    if ((word & 0xe003u) == 0x6001u) return &rule(52);
    return nullptr;
}

static const EncodingRule * match_19(uint32_t word) { return (word & (1u << 13)) ? match_21(word) : match_20(word); }

static const EncodingRule * match_25(uint32_t word) {
    if ((word & 0xec03u) == 0x8801u) return &rule(38);
    if ((word & 0xec03u) == 0x8001u) return &rule(62);
    if ((word & 0xe003u) == 0xc001u) return &rule(39);
    return nullptr;
}

static const EncodingRule * match_28(uint32_t word) {
    if ((word & 0xec03u) == 0x8401u) return &rule(61);
    return nullptr;
}

static const EncodingRule * match_29(uint32_t word) {
    if ((word & 0xfc63u) == 0x8c41u) return &rule(57);
    if ((word & 0xfc63u) == 0x8c01u) return &rule(63);
    if ((word & 0xfc63u) == 0x9c01u) return &rule(64);
    return nullptr;
}

static const EncodingRule * match_27(uint32_t word) { return (word & (1u << 11)) ? match_29(word) : match_28(word); }

static const EncodingRule * match_30(uint32_t word) {
    if ((word & 0xe003u) == 0xc001u) return &rule(39);
    return nullptr;
}

static const EncodingRule * match_26(uint32_t word) { return (word & (1u << 14)) ? match_30(word) : match_27(word); }

static const EncodingRule * match_24(uint32_t word) { return (word & (1u << 10)) ? match_26(word) : match_25(word); }

static const EncodingRule * match_31(uint32_t word) {
    if ((word & 0xe003u) == 0xe001u) return &rule(40);
    if ((word & 0xe003u) == 0xa001u) return &rule(46);
    return nullptr;
}

static const EncodingRule * match_23(uint32_t word) { return (word & (1u << 13)) ? match_31(word) : match_24(word); }

static const EncodingRule * match_36(uint32_t word) {
    if ((word & 0xfc63u) == 0x9c21u) return &rule(36);
    if ((word & 0xfc63u) == 0x8c61u) return &rule(37);
    if ((word & 0xfc63u) == 0x8c21u) return &rule(67);
    return nullptr;
}

static const EncodingRule * match_35(uint32_t word) { return (word & (1u << 11)) ? match_36(word) : match_28(word); }

static const EncodingRule * match_34(uint32_t word) { return (word & (1u << 14)) ? match_30(word) : match_35(word); }

static const EncodingRule * match_33(uint32_t word) { return (word & (1u << 10)) ? match_34(word) : match_25(word); }

static const EncodingRule * match_32(uint32_t word) { return (word & (1u << 13)) ? match_31(word) : match_33(word); }

static const EncodingRule * match_22(uint32_t word) { return (word & (1u << 5)) ? match_32(word) : match_23(word); }

static const EncodingRule * match_18(uint32_t word) { return (word & (1u << 15)) ? match_22(word) : match_19(word); }

static const EncodingRule * match_0(uint32_t word) { return (word & (1u << 0)) ? match_18(word) : match_1(word); }

static const EncodingRule * match_43(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'0003u) return &rule(146);
    if ((word & 0x0000'707fu) == 0x0000'4003u) return &rule(147);
    return nullptr;
}

static const EncodingRule * match_44(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'2007u) return &rule(113);
    if ((word & 0x0000'707fu) == 0x0000'2003u) return &rule(154);
    if ((word & 0x0000'707fu) == 0x0000'6003u) return &rule(155);
    return nullptr;
}

static const EncodingRule * match_42(uint32_t word) { return (word & (1u << 13)) ? match_44(word) : match_43(word); }

static const EncodingRule * match_45(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'2027u) return &rule(143);
    if ((word & 0x0000'707fu) == 0x0000'0023u) return &rule(168);
    if ((word & 0x0000'707fu) == 0x0000'2023u) return &rule(193);
    return nullptr;
}

static const EncodingRule * match_41(uint32_t word) { return (word & (1u << 5)) ? match_45(word) : match_42(word); }

static const EncodingRule * match_50(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'000fu) return &rule(104);
    return nullptr;
}

static const EncodingRule * match_51(uint32_t word) {
    if ((word & 0xf9f0'707fu) == 0x1000'202fu) return &rule(152);
    if ((word & 0xf800'707fu) == 0x0000'202fu) return &rule(5);
    if ((word & 0xf800'707fu) == 0x8000'202fu) return &rule(13);
    return nullptr;
}

static const EncodingRule * match_49(uint32_t word) { return (word & (1u << 5)) ? match_51(word) : match_50(word); }

static const EncodingRule * match_52(uint32_t word) {
    if ((word & 0xf800'707fu) == 0xc000'202fu) return &rule(15);
    if ((word & 0xf800'707fu) == 0x4000'202fu) return &rule(17);
    if ((word & 0x0000'707fu) == 0x0000'000fu) return &rule(104);
    return nullptr;
}

static const EncodingRule * match_48(uint32_t word) { return (word & (1u << 30)) ? match_52(word) : match_49(word); }

static const EncodingRule * match_53(uint32_t word) {
    if ((word & 0xf800'707fu) == 0x0800'202fu) return &rule(19);
    if ((word & 0xf800'707fu) == 0x1800'202fu) return &rule(170);
    if ((word & 0x0000'707fu) == 0x0000'000fu) return &rule(104);
    return nullptr;
}

static const EncodingRule * match_47(uint32_t word) { return (word & (1u << 27)) ? match_53(word) : match_48(word); }

static const EncodingRule * match_55(uint32_t word) {
    if ((word & 0xf800'707fu) == 0xa000'202fu) return &rule(9);
    if ((word & 0xf800'707fu) == 0x2000'202fu) return &rule(21);
    if ((word & 0x0000'707fu) == 0x0000'000fu) return &rule(104);
    return nullptr;
}

static const EncodingRule * match_56(uint32_t word) {
    if ((word & 0xf800'707fu) == 0x6000'202fu) return &rule(7);
    if ((word & 0xf800'707fu) == 0xe000'202fu) return &rule(11);
    if ((word & 0x0000'707fu) == 0x0000'000fu) return &rule(104);
    return nullptr;
}

static const EncodingRule * match_54(uint32_t word) { return (word & (1u << 30)) ? match_56(word) : match_55(word); }

static const EncodingRule * match_46(uint32_t word) { return (word & (1u << 29)) ? match_54(word) : match_47(word); }

static const EncodingRule * match_40(uint32_t word) { return (word & (1u << 3)) ? match_46(word) : match_41(word); }

static const EncodingRule * match_60(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'1003u) return &rule(149);
    if ((word & 0x0000'707fu) == 0x0000'5003u) return &rule(150);
    return nullptr;
}

static const EncodingRule * match_61(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'3007u) return &rule(108);
    if ((word & 0x0000'707fu) == 0x0000'3003u) return &rule(148);
    return nullptr;
}

static const EncodingRule * match_59(uint32_t word) { return (word & (1u << 13)) ? match_61(word) : match_60(word); }

static const EncodingRule * match_62(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'3027u) return &rule(132);
    if ((word & 0x0000'707fu) == 0x0000'3023u) return &rule(171);
    if ((word & 0x0000'707fu) == 0x0000'1023u) return &rule(173);
    return nullptr;
}

static const EncodingRule * match_58(uint32_t word) { return (word & (1u << 5)) ? match_62(word) : match_59(word); }

static const EncodingRule * match_67(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'100fu) return &rule(105);
    return nullptr;
}

static const EncodingRule * match_68(uint32_t word) {
    if ((word & 0xf9f0'707fu) == 0x1000'302fu) return &rule(151);
    if ((word & 0xf800'707fu) == 0x0000'302fu) return &rule(4);
    if ((word & 0xf800'707fu) == 0x8000'302fu) return &rule(12);
    return nullptr;
}

static const EncodingRule * match_66(uint32_t word) { return (word & (1u << 5)) ? match_68(word) : match_67(word); }

static const EncodingRule * match_69(uint32_t word) {
    if ((word & 0xf800'707fu) == 0xc000'302fu) return &rule(14);
    if ((word & 0xf800'707fu) == 0x4000'302fu) return &rule(16);
    if ((word & 0x0000'707fu) == 0x0000'100fu) return &rule(105);
    return nullptr;
}

static const EncodingRule * match_65(uint32_t word) { return (word & (1u << 30)) ? match_69(word) : match_66(word); }

static const EncodingRule * match_70(uint32_t word) {
    if ((word & 0xf800'707fu) == 0x0800'302fu) return &rule(18);
    if ((word & 0xf800'707fu) == 0x1800'302fu) return &rule(169);
    if ((word & 0x0000'707fu) == 0x0000'100fu) return &rule(105);
    return nullptr;
}

static const EncodingRule * match_64(uint32_t word) { return (word & (1u << 27)) ? match_70(word) : match_65(word); }

static const EncodingRule * match_72(uint32_t word) {
    if ((word & 0xf800'707fu) == 0xa000'302fu) return &rule(8);
    if ((word & 0xf800'707fu) == 0x2000'302fu) return &rule(20);
    if ((word & 0x0000'707fu) == 0x0000'100fu) return &rule(105);
    return nullptr;
}

static const EncodingRule * match_73(uint32_t word) {
    if ((word & 0xf800'707fu) == 0x6000'302fu) return &rule(6);
    if ((word & 0xf800'707fu) == 0xe000'302fu) return &rule(10);
    if ((word & 0x0000'707fu) == 0x0000'100fu) return &rule(105);
    return nullptr;
}

static const EncodingRule * match_71(uint32_t word) { return (word & (1u << 30)) ? match_73(word) : match_72(word); }

static const EncodingRule * match_63(uint32_t word) { return (word & (1u << 29)) ? match_71(word) : match_64(word); }

static const EncodingRule * match_57(uint32_t word) { return (word & (1u << 3)) ? match_63(word) : match_58(word); }

static const EncodingRule * match_39(uint32_t word) { return (word & (1u << 12)) ? match_57(word) : match_40(word); }

static const EncodingRule * match_78(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'0013u) return &rule(1);
    if ((word & 0x0000'707fu) == 0x0000'2013u) return &rule(179);
    if ((word & 0x0000'007fu) == 0x0000'0017u) return &rule(24);
    return nullptr;
}

static const EncodingRule * match_81(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x0000'0033u) return &rule(0);
    if ((word & 0xfe00'707fu) == 0x0200'0033u) return &rule(157);
    if ((word & 0xfe00'707fu) == 0x4000'0033u) return &rule(191);
    return nullptr;
}

static const EncodingRule * match_82(uint32_t word) {
    if ((word & 0x0000'007fu) == 0x0000'0037u) return &rule(153);
    return nullptr;
}

static const EncodingRule * match_80(uint32_t word) { return (word & (1u << 2)) ? match_82(word) : match_81(word); }

static const EncodingRule * match_83(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x0200'2033u) return &rule(159);
    if ((word & 0xfe00'707fu) == 0x0000'2033u) return &rule(178);
    if ((word & 0x0000'007fu) == 0x0000'0037u) return &rule(153);
    return nullptr;
}

static const EncodingRule * match_79(uint32_t word) { return (word & (1u << 13)) ? match_83(word) : match_80(word); }

static const EncodingRule * match_77(uint32_t word) { return (word & (1u << 5)) ? match_79(word) : match_78(word); }

static const EncodingRule * match_85(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'001bu) return &rule(2);
    return nullptr;
}

static const EncodingRule * match_86(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x0000'003bu) return &rule(3);
    if ((word & 0xfe00'707fu) == 0x0200'003bu) return &rule(161);
    if ((word & 0xfe00'707fu) == 0x4000'003bu) return &rule(192);
    return nullptr;
}

static const EncodingRule * match_84(uint32_t word) { return (word & (1u << 5)) ? match_86(word) : match_85(word); }

static const EncodingRule * match_76(uint32_t word) { return (word & (1u << 3)) ? match_84(word) : match_77(word); }

static const EncodingRule * match_90(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x0200'4033u) return &rule(74);
    if ((word & 0xfe00'707fu) == 0x0000'4033u) return &rule(195);
    if ((word & 0x0000'707fu) == 0x0000'4013u) return &rule(196);
    return nullptr;
}

static const EncodingRule * match_91(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x0200'403bu) return &rule(77);
    return nullptr;
}

static const EncodingRule * match_89(uint32_t word) { return (word & (1u << 3)) ? match_91(word) : match_90(word); }

static const EncodingRule * match_92(uint32_t word) {
    if ((word & 0x0000'007fu) == 0x0000'0017u) return &rule(24);
    if ((word & 0x0000'007fu) == 0x0000'0037u) return &rule(153);
    return nullptr;
}

static const EncodingRule * match_88(uint32_t word) { return (word & (1u << 2)) ? match_92(word) : match_89(word); }

static const EncodingRule * match_95(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x0000'6033u) return &rule(162);
    if ((word & 0xfe00'707fu) == 0x0200'6033u) return &rule(164);
    if ((word & 0x0000'707fu) == 0x0000'6013u) return &rule(163);
    return nullptr;
}

static const EncodingRule * match_96(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x0200'603bu) return &rule(167);
    return nullptr;
}

static const EncodingRule * match_94(uint32_t word) { return (word & (1u << 3)) ? match_96(word) : match_95(word); }

static const EncodingRule * match_93(uint32_t word) { return (word & (1u << 2)) ? match_92(word) : match_94(word); }

static const EncodingRule * match_87(uint32_t word) { return (word & (1u << 13)) ? match_93(word) : match_88(word); }

static const EncodingRule * match_75(uint32_t word) { return (word & (1u << 14)) ? match_87(word) : match_76(word); }

static const EncodingRule * match_101(uint32_t word) {
    if ((word & 0xfc00'707fu) == 0x0000'1013u) return &rule(175);
    if ((word & 0xfc00'707fu) == 0x4000'5013u) return &rule(183);
    if ((word & 0xfc00'707fu) == 0x0000'5013u) return &rule(188);
    return nullptr;
}

static const EncodingRule * match_102(uint32_t word) {
    if ((word & 0x0000'007fu) == 0x0000'0017u) return &rule(24);
    return nullptr;
}

static const EncodingRule * match_100(uint32_t word) { return (word & (1u << 2)) ? match_102(word) : match_101(word); }

static const EncodingRule * match_103(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'7013u) return &rule(23);
    if ((word & 0x0000'707fu) == 0x0000'3013u) return &rule(180);
    if ((word & 0x0000'007fu) == 0x0000'0017u) return &rule(24);
    return nullptr;
}

static const EncodingRule * match_99(uint32_t word) { return (word & (1u << 13)) ? match_103(word) : match_100(word); }

static const EncodingRule * match_104(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x0000'101bu) return &rule(176);
    if ((word & 0xfe00'707fu) == 0x4000'501bu) return &rule(184);
    if ((word & 0xfe00'707fu) == 0x0000'501bu) return &rule(189);
    return nullptr;
}

static const EncodingRule * match_98(uint32_t word) { return (word & (1u << 3)) ? match_104(word) : match_99(word); }

static const EncodingRule * match_109(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x0000'1033u) return &rule(174);
    if ((word & 0xfe00'707fu) == 0x4000'5033u) return &rule(182);
    if ((word & 0xfe00'707fu) == 0x0000'5033u) return &rule(187);
    return nullptr;
}

static const EncodingRule * match_110(uint32_t word) {
    if ((word & 0x0000'007fu) == 0x0000'0037u) return &rule(153);
    return nullptr;
}

static const EncodingRule * match_108(uint32_t word) { return (word & (1u << 2)) ? match_110(word) : match_109(word); }

static const EncodingRule * match_111(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x0000'7033u) return &rule(22);
    if ((word & 0xfe00'707fu) == 0x0000'3033u) return &rule(181);
    if ((word & 0x0000'007fu) == 0x0000'0037u) return &rule(153);
    return nullptr;
}

static const EncodingRule * match_107(uint32_t word) { return (word & (1u << 13)) ? match_111(word) : match_108(word); }

static const EncodingRule * match_112(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x0000'103bu) return &rule(177);
    if ((word & 0xfe00'707fu) == 0x4000'503bu) return &rule(185);
    if ((word & 0xfe00'707fu) == 0x0000'503bu) return &rule(190);
    return nullptr;
}

static const EncodingRule * match_106(uint32_t word) { return (word & (1u << 3)) ? match_112(word) : match_107(word); }

static const EncodingRule * match_115(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x0200'5033u) return &rule(75);
    if ((word & 0xfe00'707fu) == 0x0200'503bu) return &rule(76);
    if ((word & 0xfe00'707fu) == 0x0200'1033u) return &rule(158);
    return nullptr;
}

static const EncodingRule * match_116(uint32_t word) {
    if ((word & 0x0000'007fu) == 0x0000'0037u) return &rule(153);
    return nullptr;
}

static const EncodingRule * match_114(uint32_t word) { return (word & (1u << 2)) ? match_116(word) : match_115(word); }

static const EncodingRule * match_118(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x0200'3033u) return &rule(160);
    if ((word & 0xfe00'707fu) == 0x0200'7033u) return &rule(165);
    if ((word & 0xfe00'707fu) == 0x0200'703bu) return &rule(166);
    return nullptr;
}

static const EncodingRule * match_117(uint32_t word) { return (word & (1u << 2)) ? match_116(word) : match_118(word); }

static const EncodingRule * match_113(uint32_t word) { return (word & (1u << 13)) ? match_117(word) : match_114(word); }

static const EncodingRule * match_105(uint32_t word) { return (word & (1u << 25)) ? match_113(word) : match_106(word); }

static const EncodingRule * match_97(uint32_t word) { return (word & (1u << 5)) ? match_105(word) : match_98(word); }

static const EncodingRule * match_74(uint32_t word) { return (word & (1u << 12)) ? match_97(word) : match_75(word); }

static const EncodingRule * match_38(uint32_t word) { return (word & (1u << 4)) ? match_74(word) : match_39(word); }

static const EncodingRule * match_124(uint32_t word) {
    if ((word & 0x0600'007fu) == 0x0000'0043u) return &rule(115);
    if ((word & 0x0600'007fu) == 0x0000'004bu) return &rule(131);
    return nullptr;
}

static const EncodingRule * match_125(uint32_t word) {
    if ((word & 0x0600'007fu) == 0x0000'0047u) return &rule(121);
    if ((word & 0x0600'007fu) == 0x0000'004fu) return &rule(129);
    return nullptr;
}

static const EncodingRule * match_123(uint32_t word) { return (word & (1u << 2)) ? match_125(word) : match_124(word); }

static const EncodingRule * match_129(uint32_t word) {
    if ((word & 0xfe00'007fu) == 0x0000'0053u) return &rule(81);
    if ((word & 0xfe00'007fu) == 0x1000'0053u) return &rule(123);
    return nullptr;
}

static const EncodingRule * match_130(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x2000'0053u) return &rule(134);
    if ((word & 0xfe00'707fu) == 0x2000'1053u) return &rule(136);
    if ((word & 0xfe00'707fu) == 0x2000'2053u) return &rule(138);
    return nullptr;
}

static const EncodingRule * match_128(uint32_t word) { return (word & (1u << 29)) ? match_130(word) : match_129(word); }

static const EncodingRule * match_131(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0xa000'2053u) return &rule(107);
    if ((word & 0xfe00'707fu) == 0xa000'0053u) return &rule(110);
    if ((word & 0xfe00'707fu) == 0xa000'1053u) return &rule(112);
    return nullptr;
}

static const EncodingRule * match_127(uint32_t word) { return (word & (1u << 31)) ? match_131(word) : match_128(word); }

static const EncodingRule * match_133(uint32_t word) {
    if ((word & 0xfe00'007fu) == 0x1800'0053u) return &rule(103);
    if ((word & 0xfe00'007fu) == 0x0800'0053u) return &rule(142);
    return nullptr;
}

static const EncodingRule * match_134(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x2800'1053u) return &rule(117);
    if ((word & 0xfe00'707fu) == 0x2800'0053u) return &rule(119);
    return nullptr;
}

static const EncodingRule * match_132(uint32_t word) { return (word & (1u << 29)) ? match_134(word) : match_133(word); }

static const EncodingRule * match_126(uint32_t word) { return (word & (1u << 27)) ? match_132(word) : match_127(word); }

static const EncodingRule * match_122(uint32_t word) { return (word & (1u << 4)) ? match_126(word) : match_123(word); }

static const EncodingRule * match_138(uint32_t word) {
    if ((word & 0x0600'007fu) == 0x0000'0043u) return &rule(115);
    if ((word & 0x0600'007fu) == 0x0000'004bu) return &rule(131);
    return nullptr;
}

static const EncodingRule * match_139(uint32_t word) {
    if ((word & 0x0600'007fu) == 0x0000'0047u) return &rule(121);
    if ((word & 0x0600'007fu) == 0x0000'004fu) return &rule(129);
    return nullptr;
}

static const EncodingRule * match_137(uint32_t word) { return (word & (1u << 2)) ? match_139(word) : match_138(word); }

static const EncodingRule * match_142(uint32_t word) {
    if ((word & 0xfff0'007fu) == 0xc020'0053u) return &rule(90);
    if ((word & 0xfff0'007fu) == 0xc000'0053u) return &rule(99);
    return nullptr;
}

static const EncodingRule * match_143(uint32_t word) {
    if ((word & 0xfff0'707fu) == 0xe000'1053u) return &rule(83);
    if ((word & 0xfff0'707fu) == 0xe000'0053u) return &rule(127);
    return nullptr;
}

static const EncodingRule * match_141(uint32_t word) { return (word & (1u << 29)) ? match_143(word) : match_142(word); }

static const EncodingRule * match_144(uint32_t word) {
    if ((word & 0xfff0'007fu) == 0xc030'0053u) return &rule(92);
    if ((word & 0xfff0'007fu) == 0x4010'0053u) return &rule(93);
    if ((word & 0xfff0'007fu) == 0xc010'0053u) return &rule(101);
    return nullptr;
}

static const EncodingRule * match_140(uint32_t word) { return (word & (1u << 20)) ? match_144(word) : match_141(word); }

static const EncodingRule * match_136(uint32_t word) { return (word & (1u << 4)) ? match_140(word) : match_137(word); }

static const EncodingRule * match_148(uint32_t word) {
    if ((word & 0xfff0'707fu) == 0xf000'0053u) return &rule(125);
    if ((word & 0xfff0'007fu) == 0xd000'0053u) return &rule(96);
    if ((word & 0xfff0'007fu) == 0x5800'0053u) return &rule(140);
    return nullptr;
}

static const EncodingRule * match_149(uint32_t word) {
    if ((word & 0xfff0'007fu) == 0xd020'0053u) return &rule(94);
    return nullptr;
}

static const EncodingRule * match_147(uint32_t word) { return (word & (1u << 21)) ? match_149(word) : match_148(word); }

static const EncodingRule * match_150(uint32_t word) {
    if ((word & 0xfff0'007fu) == 0xd030'0053u) return &rule(95);
    if ((word & 0xfff0'007fu) == 0xd010'0053u) return &rule(97);
    return nullptr;
}

static const EncodingRule * match_146(uint32_t word) { return (word & (1u << 20)) ? match_150(word) : match_147(word); }

static const EncodingRule * match_145(uint32_t word) { return (word & (1u << 4)) ? match_146(word) : match_137(word); }

static const EncodingRule * match_135(uint32_t word) { return (word & (1u << 28)) ? match_145(word) : match_136(word); }

static const EncodingRule * match_121(uint32_t word) { return (word & (1u << 30)) ? match_135(word) : match_122(word); }

static const EncodingRule * match_154(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'0063u) return &rule(25);
    if ((word & 0x0000'707fu) == 0x0000'4063u) return &rule(28);
    if ((word & 0x0000'707fu) == 0x0000'6063u) return &rule(29);
    return nullptr;
}

static const EncodingRule * match_155(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'0067u) return &rule(145);
    if ((word & 0x0000'007fu) == 0x0000'006fu) return &rule(144);
    return nullptr;
}

static const EncodingRule * match_153(uint32_t word) { return (word & (1u << 2)) ? match_155(word) : match_154(word); }

static const EncodingRule * match_157(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'5063u) return &rule(26);
    if ((word & 0x0000'707fu) == 0x0000'7063u) return &rule(27);
    if ((word & 0x0000'707fu) == 0x0000'1063u) return &rule(30);
    return nullptr;
}

static const EncodingRule * match_158(uint32_t word) {
    if ((word & 0x0000'007fu) == 0x0000'006fu) return &rule(144);
    return nullptr;
}

static const EncodingRule * match_156(uint32_t word) { return (word & (1u << 2)) ? match_158(word) : match_157(word); }

static const EncodingRule * match_152(uint32_t word) { return (word & (1u << 12)) ? match_156(word) : match_153(word); }

static const EncodingRule * match_162(uint32_t word) {
    if ((word & 0xffff'ffffu) == 0x0000'0073u) return &rule(79);
    if ((word & 0xffff'ffffu) == 0x3020'0073u) return &rule(156);
    if ((word & 0xffff'ffffu) == 0x1020'0073u) return &rule(186);
    return nullptr;
}

static const EncodingRule * match_163(uint32_t word) {
    if ((word & 0xffff'ffffu) == 0x0010'0073u) return &rule(78);
    if ((word & 0xffff'ffffu) == 0x1050'0073u) return &rule(194);
    return nullptr;
}

static const EncodingRule * match_161(uint32_t word) { return (word & (1u << 20)) ? match_163(word) : match_162(word); }

static const EncodingRule * match_164(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'2073u) return &rule(70);
    if ((word & 0x0000'707fu) == 0x0000'6073u) return &rule(71);
    return nullptr;
}

static const EncodingRule * match_160(uint32_t word) { return (word & (1u << 13)) ? match_164(word) : match_161(word); }

static const EncodingRule * match_166(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'1073u) return &rule(72);
    if ((word & 0x0000'707fu) == 0x0000'5073u) return &rule(73);
    return nullptr;
}

static const EncodingRule * match_167(uint32_t word) {
    if ((word & 0x0000'707fu) == 0x0000'3073u) return &rule(68);
    if ((word & 0x0000'707fu) == 0x0000'7073u) return &rule(69);
    return nullptr;
}

static const EncodingRule * match_165(uint32_t word) { return (word & (1u << 13)) ? match_167(word) : match_166(word); }

static const EncodingRule * match_159(uint32_t word) { return (word & (1u << 12)) ? match_165(word) : match_160(word); }

static const EncodingRule * match_151(uint32_t word) { return (word & (1u << 4)) ? match_159(word) : match_152(word); }

static const EncodingRule * match_120(uint32_t word) { return (word & (1u << 5)) ? match_151(word) : match_121(word); }

static const EncodingRule * match_172(uint32_t word) {
    if ((word & 0x0600'007fu) == 0x0200'0043u) return &rule(114);
    if ((word & 0x0600'007fu) == 0x0200'004bu) return &rule(130);
    return nullptr;
}

static const EncodingRule * match_173(uint32_t word) {
    if ((word & 0x0600'007fu) == 0x0200'0047u) return &rule(120);
    if ((word & 0x0600'007fu) == 0x0200'004fu) return &rule(128);
    return nullptr;
}

static const EncodingRule * match_171(uint32_t word) { return (word & (1u << 2)) ? match_173(word) : match_172(word); }

static const EncodingRule * match_177(uint32_t word) {
    if ((word & 0xfe00'007fu) == 0x0200'0053u) return &rule(80);
    if ((word & 0xfe00'007fu) == 0x1200'0053u) return &rule(122);
    return nullptr;
}

static const EncodingRule * match_178(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x2200'0053u) return &rule(133);
    if ((word & 0xfe00'707fu) == 0x2200'1053u) return &rule(135);
    if ((word & 0xfe00'707fu) == 0x2200'2053u) return &rule(137);
    return nullptr;
}

static const EncodingRule * match_176(uint32_t word) { return (word & (1u << 29)) ? match_178(word) : match_177(word); }

static const EncodingRule * match_179(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0xa200'2053u) return &rule(106);
    if ((word & 0xfe00'707fu) == 0xa200'0053u) return &rule(109);
    if ((word & 0xfe00'707fu) == 0xa200'1053u) return &rule(111);
    return nullptr;
}

static const EncodingRule * match_175(uint32_t word) { return (word & (1u << 31)) ? match_179(word) : match_176(word); }

static const EncodingRule * match_181(uint32_t word) {
    if ((word & 0xfe00'007fu) == 0x1a00'0053u) return &rule(102);
    if ((word & 0xfe00'007fu) == 0x0a00'0053u) return &rule(141);
    return nullptr;
}

static const EncodingRule * match_182(uint32_t word) {
    if ((word & 0xfe00'707fu) == 0x2a00'1053u) return &rule(116);
    if ((word & 0xfe00'707fu) == 0x2a00'0053u) return &rule(118);
    return nullptr;
}

static const EncodingRule * match_180(uint32_t word) { return (word & (1u << 29)) ? match_182(word) : match_181(word); }

static const EncodingRule * match_174(uint32_t word) { return (word & (1u << 27)) ? match_180(word) : match_175(word); }

static const EncodingRule * match_170(uint32_t word) { return (word & (1u << 4)) ? match_174(word) : match_171(word); }

static const EncodingRule * match_186(uint32_t word) {
    if ((word & 0x0600'007fu) == 0x0200'0043u) return &rule(114);
    if ((word & 0x0600'007fu) == 0x0200'004bu) return &rule(130);
    return nullptr;
}

static const EncodingRule * match_187(uint32_t word) {
    if ((word & 0x0600'007fu) == 0x0200'0047u) return &rule(120);
    if ((word & 0x0600'007fu) == 0x0200'004fu) return &rule(128);
    return nullptr;
}

static const EncodingRule * match_185(uint32_t word) { return (word & (1u << 2)) ? match_187(word) : match_186(word); }

static const EncodingRule * match_190(uint32_t word) {
    if ((word & 0xfff0'007fu) == 0x4200'0053u) return &rule(86);
    if ((word & 0xfff0'007fu) == 0xc220'0053u) return &rule(89);
    if ((word & 0xfff0'007fu) == 0xc200'0053u) return &rule(98);
    return nullptr;
}

static const EncodingRule * match_191(uint32_t word) {
    if ((word & 0xfff0'707fu) == 0xe200'1053u) return &rule(82);
    if ((word & 0xfff0'707fu) == 0xe200'0053u) return &rule(126);
    return nullptr;
}

static const EncodingRule * match_189(uint32_t word) { return (word & (1u << 29)) ? match_191(word) : match_190(word); }

static const EncodingRule * match_192(uint32_t word) {
    if ((word & 0xfff0'007fu) == 0xc230'0053u) return &rule(91);
    if ((word & 0xfff0'007fu) == 0xc210'0053u) return &rule(100);
    return nullptr;
}

static const EncodingRule * match_188(uint32_t word) { return (word & (1u << 20)) ? match_192(word) : match_189(word); }

static const EncodingRule * match_184(uint32_t word) { return (word & (1u << 4)) ? match_188(word) : match_185(word); }

static const EncodingRule * match_196(uint32_t word) {
    if ((word & 0xfff0'707fu) == 0xf200'0053u) return &rule(124);
    if ((word & 0xfff0'007fu) == 0xd200'0053u) return &rule(87);
    if ((word & 0xfff0'007fu) == 0x5a00'0053u) return &rule(139);
    return nullptr;
}

static const EncodingRule * match_197(uint32_t word) {
    if ((word & 0xfff0'007fu) == 0xd220'0053u) return &rule(84);
    return nullptr;
}

static const EncodingRule * match_195(uint32_t word) { return (word & (1u << 21)) ? match_197(word) : match_196(word); }

static const EncodingRule * match_198(uint32_t word) {
    if ((word & 0xfff0'007fu) == 0xd230'0053u) return &rule(85);
    if ((word & 0xfff0'007fu) == 0xd210'0053u) return &rule(88);
    return nullptr;
}

static const EncodingRule * match_194(uint32_t word) { return (word & (1u << 20)) ? match_198(word) : match_195(word); }

static const EncodingRule * match_193(uint32_t word) { return (word & (1u << 4)) ? match_194(word) : match_185(word); }

static const EncodingRule * match_183(uint32_t word) { return (word & (1u << 28)) ? match_193(word) : match_184(word); }

static const EncodingRule * match_169(uint32_t word) { return (word & (1u << 30)) ? match_183(word) : match_170(word); }

static const EncodingRule * match_201(uint32_t word) {
    if ((word & 0xfe00'7fffu) == 0x1200'0073u) return &rule(172);
    if ((word & 0x0000'707fu) == 0x0000'2073u) return &rule(70);
    if ((word & 0x0000'707fu) == 0x0000'6073u) return &rule(71);
    return nullptr;
}

static const EncodingRule * match_200(uint32_t word) { return (word & (1u << 12)) ? match_165(word) : match_201(word); }

static const EncodingRule * match_199(uint32_t word) { return (word & (1u << 4)) ? match_200(word) : match_152(word); }

static const EncodingRule * match_168(uint32_t word) { return (word & (1u << 5)) ? match_199(word) : match_169(word); }

static const EncodingRule * match_119(uint32_t word) { return (word & (1u << 25)) ? match_168(word) : match_120(word); }

static const EncodingRule * match_37(uint32_t word) { return (word & (1u << 6)) ? match_119(word) : match_38(word); }

static const EncodingRule * match(uint32_t word, size_t size) { return size == 2 ? match_0(word) : match_37(word); }
// END GENERATED ENCODINGS
