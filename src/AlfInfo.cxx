#include "AlfInfo.h"
#include <fstream>
#include "logging.h"

void AlfInfo::rpcHandler()
{
    std::ifstream file(MetadataFile.data());
    if(file.is_open() == false){
        ALF_LOG_ERROR("Metadata file is missing! Expected: %s", MetadataFile.data());
    }
    std::string response;
    std::string content(std::istreambuf_iterator<char>(file), (std::istreambuf_iterator<char>()));
    setData(content.c_str());
}


bool AlfInfo::isMetadataFileAvailable()
{
    std::ifstream file(MetadataFile.data());
    if(file.is_open() == false){
        ALF_LOG_ERROR("Metadata file is missing! Expected: %s", MetadataFile.data());
        return false;
    }
    return true;
}