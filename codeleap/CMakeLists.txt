# Conditional formatting: rules that change setup items from other values.
lh_add_library(lh_cf
    ConditionalFormatting/LH_QtCFInstance.cpp ConditionalFormatting/LH_QtCFInstance.h
    ConditionalFormatting/cf_rule.cpp ConditionalFormatting/cf_rule.h
    ConditionalFormatting/cf_sources_targets.h
)
target_compile_definitions(lh_cf PRIVATE LH_CF_LIBRARY PUBLIC LH_CF)
target_include_directories(lh_cf PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/ConditionalFormatting")
target_link_libraries(lh_cf PUBLIC lh_api5plugin Qt6::Xml)

# Translation of the fixed texts of a plugin.
lh_add_library(lh_simpletranslator
    SimpleTranslator/SimpleTranslator.cpp SimpleTranslator/SimpleTranslator.h
)
target_compile_definitions(lh_simpletranslator PRIVATE SIMPLETRANSLATOR LH_SIMPLETRANSLATOR_LIBRARY)
target_include_directories(lh_simpletranslator PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/SimpleTranslator")
target_link_libraries(lh_simpletranslator PUBLIC lh_api5plugin PRIVATE Qt6::Network)

# Data lines of graphs and monitoring: a header only.
add_library(lh_datacollection INTERFACE)
target_include_directories(lh_datacollection INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/DataCollection")
