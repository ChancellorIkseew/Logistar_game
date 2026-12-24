#pragma once
#include <filesystem>
#include <string>
#include "config.hpp"

class Shader {
    unsigned int handle = 0;
    std::string name;
public:
    Shader() = default;
    Shader(const std::filesystem::path& path, const unsigned int type);
    Shader& operator=(Shader&& other) noexcept;
    Shader(Shader&& other) noexcept;
    ~Shader();
    //
    unsigned int getHandle() const noexcept { return handle; }
    const std::string& getName() const noexcept { return name; }
private:
    t1_disable_copy(Shader)
};

class VShader {
    Shader shader;
public:
    VShader() = default;
    VShader(const std::filesystem::path& path);
    VShader& operator=(VShader&&) noexcept = default;
    VShader(VShader&&) noexcept = default;
    ~VShader() = default;
    //
    unsigned int getHandle() const noexcept { return shader.getHandle(); }
    const std::string& getName() const noexcept { return shader.getName(); }
};

class FShader {
    Shader shader;
public:
    FShader() = default;
    FShader(const std::filesystem::path& path);
    FShader& operator=(FShader&&) noexcept = default;
    FShader(FShader&&) noexcept = default;
    ~FShader() = default;
    //
    unsigned int getHandle() const noexcept { return shader.getHandle(); }
    const std::string& getName() const noexcept { return shader.getName(); }
};
