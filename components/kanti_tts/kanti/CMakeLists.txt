idf_component_register(SRCS "src/voice.c" "src/kanti.c" "src/engine/g2p.c" "src/rv.S"
  INCLUDE_DIRS "src" PRIV_REQUIRES freertos)
target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -fwrapv -fno-strict-aliasing -fno-fast-math -ffp-contract=off -Wno-error)
target_compile_definitions(${COMPONENT_LIB} PRIVATE KT_WEIGHTS="kt_weights.h" KANTI_COMPACT)
