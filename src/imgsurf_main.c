#include "imgsurf_main.h"
#include "im_print_macros.h"

#include "pd_util.h"
#include "pd_path.h"

f_internal void findFormat
(
    const char *path,
    u08        *format
){
    u32 dot = 0;

    u32 i = 0;
    while(path[i] != '\0')
    {
        if(path[i] == '.')
        {
            dot = i;
        }
        ++i;
    }

    if(dot == 0)
    {
        IM_ERROR("path '%s' does not look like a file.", path);
        return;
    }

    if(dot + 3 > i || i > dot + 4)
    {
        IM_ERROR("file extension '%s' does not look valid.", path + dot);
        return;
    }

    if(path[dot + 1] == 'p' && path[dot + 2] == 'n' && path[dot + 3] == 'g')
    {
        *format = IM_FILE_PNG;
    }
    else if(path[dot + 1] == 'b' && path[dot + 2] == 'm' && path[dot + 3] == 'p')
    {
        *format = IM_FILE_BMP;
    }
    else if(path[dot + 1] == 'w' && path[dot + 2] == 'e' &&
            path[dot + 3] == 'b' && path[dot + 4] == 'p')
    {
        *format = IM_FILE_WEBP;
    }
    else if(path[dot + 1] == 'a' && path[dot + 2] == 'v' &&
            path[dot + 3] == 'i' && path[dot + 4] == 'f')
    {
        *format = IM_FILE_AVIF;
    }
    else if(path[dot + 1] == 'q' && path[dot + 2] == 'o' && path[dot + 3] == 'i')
    {
        *format = IM_FILE_QOI;
    }
    else if(path[dot + 1] == 'j' && path[dot + 2] == 'x' && path[dot + 3] == 'l')
    {
        *format = IM_FILE_JXL;
    }
    else
    {
        IM_ERROR("invalid file extension in path: '%s'.", path);
        return;
    }
}

f_internal bool verifyArgs
(
    u08 format,
    u08 channels,
    u08 bitdepth
){
    if(format == U08MAX)
    {
        IM_ERROR("file format unsupported. Use .qoi/.png/.bmp/.webp/.avif/.jxl");
        return false;
    }

    if(!bitdepth)
    {
        IM_ERROR("bitdepth cannot be null.");
        return false;
    }

    if(channels > IM_CHANNELS_MAX)
    {
        IM_ERROR("invalid colour channels specified.");
        return false;
    }
    return true;
}

// TODO: probably want to peek n bytes and figure out magic bytes, same as peekfile.
// That way, we don't have to trust the file extension.
u08* imLoadFile
(
    const char *path,
    u32        *width,
    u32        *height,
    u08        channels,
    u08        bitdepth,
    u64        *bytesRead
){
    u08 *image = 0;
    u08 format = U08MAX;

    findFormat(path, &format);
    if(!verifyArgs(format, channels, bitdepth))
    {
        return 0;
    }

    StringView path_sv = pdCstrSV(path);
    u08        code    = pdVerifyPath(path_sv);
    if(code == PD_TYPE_ERROR)
    {
        IM_ERROR("path '%s' is not valid.", path);
        return 0;
    }
    if(code == PD_TYPE_DIRECTORY)
    {
        IM_ERROR("path '%s' is a directory.", path);
        return 0;
    }
    else if(code != PD_TYPE_FILE)
    {
        IM_ERROR("verifying the path '%s' has failed.", path);
        return 0;
    }

    BinBuffer file = pdReadBinFile(path);
    if(!file.data)
    {
        IM_ERROR("could not open file '%s' for reading.", path);
        return 0;
    }

    switch(format)
    {
        case IM_FILE_QOI:
        {
            if(bitdepth != 8)
            {
                IM_ERROR("only a bitdepth of 8 is supported by QOI.");
                return 0;
            }

            image = loadQOI(&file, width, height, channels, bytesRead);

            break;
        }
        case IM_FILE_PNG:
        {
            if(bitdepth > 2 && bitdepth != 4 && bitdepth != 8 && bitdepth != 16)
            {
                IM_ERROR("only bitdepths of 1, 2, 4, 8 or 16 are supported by PNG.");
                return 0;
            }

            image = loadPNG(&file, width, height, channels, bytesRead);

            break;
        }
        case IM_FILE_BMP:
        {
            image = loadBMP(&file, width, height, channels, bytesRead);
            break;
        }
        case IM_FILE_WEBP:
        {
            IM_WARN("format WEBP not implemented yet.");
            return 0;
        }
        case IM_FILE_AVIF:
        {
            IM_WARN("format AVIF not implemented yet.");
            return 0;
        }
        case IM_FILE_JXL:
        {
            IM_WARN("format JXL not implemented yet.");
            return 0;
        }
        default:
        {
            IM_ERROR("unknown format; unsupported.");
            return 0;
        }
    }

    free(file.data);
    return image;
}

// TODO: instead of having to pass a file format, probably peek from here.
u08* imLoadPtr
(
    BinBuffer *file,
    u08       fileFormat,
    u32       *width,
    u32       *height,
    u08       channels,
    u08       bitdepth,
    u64       *bytesRead
){
    if(fileFormat == IM_FILE_QOI)
    {
        if(bitdepth != 8)
        {
            IM_ERROR("only a bitdepth of 8 is supported by QOI.");
            return 0;
        }
        return loadQOI(file, width, height, channels, bytesRead);
    }
    else if(fileFormat == IM_FILE_PNG)
    {
        return loadPNG(file, width, height, channels, bytesRead);
    }
    else if(fileFormat == IM_FILE_BMP)
    {
        return loadBMP(file, width, height, channels, bytesRead);
    }

    IM_ERROR("format unsupported or not implemented yet. Try QOI/PNG/BMP.");
    return 0;
}

bool imWriteFile
(
    const char *path,
    void       *data,
    u32        width,
    u32        height,
    u08        channels,
    u08        bitdepth,
    u08        fileFormat
){
    if(!data)
    {
        IM_ERROR("data cannot be null.");
        return false;
    }

    u08 readFileFormat = U08MAX;
    findFormat(path, &readFileFormat);
    if(!verifyArgs(readFileFormat, channels, bitdepth))
    {
        return 0;
    }

    FILE *file = fopen(path, "wb");
    if(!file)
    {
        IM_ERROR("could not open the file '%s' for writing", path);
        return false;
    }

    switch(fileFormat)
    {
        case IM_FILE_QOI:
        {
            if(bitdepth != 8)
            {
                IM_ERROR("only a bitdepth of 8 is supported by QOI");
                fclose(file);
                return false;
            }

            if(!writeQOI(file, data, width, height, channels))
            {
                IM_ERROR("couldn't write .qoi file.");
                fclose(file);
                return false;
            }

            break;
        }
        case IM_FILE_PNG:
        {
            if(bitdepth > 2 && bitdepth != 4 && bitdepth != 8 && bitdepth != 16)
            {
                IM_ERROR("only bitdepths of 1, 2, 4, 8 or 16 are supported by PNG.");
                fclose(file);
                return false;
            }

            if(!writePNG(file, data, width, height, channels))
            {
                IM_ERROR("couldn't write .png file.");
                fclose(file);
                return false;
            }

            break;
        }
        case IM_FILE_BMP:
        {
            if(!writeBMP(file, data, width, height, channels))
            {
                IM_ERROR("couldn't write .bmp file.");
                fclose(file);
                return false;
            }

            break;
        }
        case IM_FILE_WEBP:
        {
            IM_WARN("format WEBP not implemented yet.");
            fclose(file);
            return false;
        }
        case IM_FILE_AVIF:
        {
            IM_WARN("format AVIF not implemented yet.");
            fclose(file);
            return false;
        }
        case IM_FILE_JXL:
        {
            IM_WARN("format JXL not implemented yet.");
            fclose(file);
            return false;
        }
        default:
        {
            IM_ERROR("unknown format; unsupported.");
            fclose(file);
            return false;
        }
    }

    fclose(file);
    return true;
}

void imWritePtr
(
    FILE *file,
    void *data,
    u08  fileFormat,
    u32  width,
    u32  height,
    u08  channels,
    u08  bitdepth
){
    if(fileFormat == IM_FILE_QOI)
    {
        if(!writeQOI(file, data, width, height, channels))
        {
            IM_ERROR("imWritePtr failed to write QOI file to pointer.");
        }
        return;
    }
    else if(fileFormat == IM_FILE_PNG)
    {
        if(!writePNG(file, data, width, height, channels))
        {
            IM_ERROR("imWritePtr failed to write PNG file to pointer.");
        }
        return;
    }
    else if(fileFormat == IM_FILE_BMP)
    {
        if(!writeBMP(file, data, width, height, channels))
        {
            IM_ERROR("imWritePtr failed to write BMP file to pointer.");
        }
        return;
    }

    IM_ERROR("format not implemented yet. Try QOI/PNG/BMP.");
}
