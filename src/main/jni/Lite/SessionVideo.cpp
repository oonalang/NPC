#include "SessionVideo.h"

#if defined(__ANDROID__)
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <GLES2/gl2ext.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

namespace lite_video {
namespace {

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
// Same video metadata as the Java launcher's OnlineRelease catalog.
constexpr char catalogUrl[] = "https://ethnir.x10.mx/online-release.php?action=catalog";
constexpr std::size_t catalogLimit = 32768;
constexpr auto renderInterval = 41667us;
constexpr auto visibilityTimeout = 1500ms;

class ThreadEnv {
    JavaVM* vm_;
    JNIEnv* env_ = nullptr;
    bool attached_ = false;

public:
    explicit ThreadEnv(JavaVM* vm) : vm_(vm) {
        if (!vm_) return;
        const auto result = vm_->GetEnv(reinterpret_cast<void**>(&env_), JNI_VERSION_1_6);
        if (result == JNI_EDETACHED)
            attached_ = vm_->AttachCurrentThreadAsDaemon(&env_, nullptr) == JNI_OK;
        if (result != JNI_OK && !attached_) env_ = nullptr;
    }
    ~ThreadEnv() { if (attached_) vm_->DetachCurrentThread(); }
    JNIEnv* Get() const { return env_; }
};

bool JniOk(JNIEnv* env) {
    if (!env->ExceptionCheck()) return true;
    env->ExceptionClear();
    return false;
}

class LocalFrame {
    JNIEnv* env_;
    bool open_;

public:
    explicit LocalFrame(JNIEnv* env) : env_(env), open_(env_->PushLocalFrame(32) == JNI_OK) {}
    ~LocalFrame() {
        JniOk(env_);
        if (open_) env_->PopLocalFrame(nullptr);
    }
    explicit operator bool() const { return open_; }
};

jmethodID Method(JNIEnv* env, jclass type, const char* name, const char* signature) {
    return type && !env->ExceptionCheck() ? env->GetMethodID(type, name, signature) : nullptr;
}

std::string Text(JNIEnv* env, jstring value) {
    if (!value || env->ExceptionCheck()) return {};
    const char* chars = env->GetStringUTFChars(value, nullptr);
    if (!chars) return {};
    std::string text(chars);
    env->ReleaseStringUTFChars(value, chars);
    return text;
}

std::optional<std::string> ReadCatalog(JNIEnv* env, jobject connection, jclass type) {
    const auto redirects = Method(env, type, "setInstanceFollowRedirects", "(Z)V");
    const auto cache = Method(env, type, "setUseCaches", "(Z)V");
    const auto connectTimeout = Method(env, type, "setConnectTimeout", "(I)V");
    const auto readTimeout = Method(env, type, "setReadTimeout", "(I)V");
    const auto status = Method(env, type, "getResponseCode", "()I");
    const auto contentType = Method(env, type, "getContentType", "()Ljava/lang/String;");
    const auto input = Method(env, type, "getInputStream", "()Ljava/io/InputStream;");
    if (!redirects || !cache || !connectTimeout || !readTimeout || !status || !contentType || !input) return {};
    env->CallVoidMethod(connection, redirects, JNI_FALSE);
    if (JniOk(env)) env->CallVoidMethod(connection, cache, JNI_FALSE);
    if (JniOk(env)) env->CallVoidMethod(connection, connectTimeout, 5000);
    if (JniOk(env)) env->CallVoidMethod(connection, readTimeout, 5000);
    if (!JniOk(env) || env->CallIntMethod(connection, status) != 200 || !JniOk(env)) return {};
    const auto mime = static_cast<jstring>(env->CallObjectMethod(connection, contentType));
    if (Text(env, mime).compare(0, 16, "application/json") != 0) return {};
    const auto stream = env->CallObjectMethod(connection, input);
    if (!JniOk(env) || !stream) return {};
    const auto streamType = env->GetObjectClass(stream);
    const auto read = Method(env, streamType, "read", "([B)I");
    if (!read) return {};
    const auto bytes = env->NewByteArray(4096);
    if (!JniOk(env) || !bytes) return {};

    std::string body;
    const auto deadline = Clock::now() + 8s;
    while (Clock::now() < deadline) {
        const jint count = env->CallIntMethod(stream, read, bytes);
        if (!JniOk(env)) return {};
        if (count == -1) return body;
        if (count <= 0 || count > 4096 || body.size() + count > catalogLimit) return {};
        jbyte buffer[4096];
        env->GetByteArrayRegion(bytes, 0, count, buffer);
        if (!JniOk(env)) return {};
        body.append(reinterpret_cast<const char*>(buffer), static_cast<std::size_t>(count));
    }
    return {};
}

std::optional<std::string> CatalogVideo(JNIEnv* env) {
    LocalFrame locals(env);
    if (!locals) return {};
    const auto urlType = env->FindClass("java/net/URL");
    const auto makeUrl = Method(env, urlType, "<init>", "(Ljava/lang/String;)V");
    const auto open = Method(env, urlType, "openConnection", "()Ljava/net/URLConnection;");
    if (!makeUrl || !open) return {};
    const auto address = env->NewStringUTF(catalogUrl);
    if (!JniOk(env) || !address) return {};
    const auto url = env->NewObject(urlType, makeUrl, address);
    if (!JniOk(env) || !url) return {};
    const auto connection = env->CallObjectMethod(url, open);
    if (!JniOk(env) || !connection) return {};
    const auto connectionType = env->GetObjectClass(connection);
    const auto disconnect = Method(env, connectionType, "disconnect", "()V");
    if (!disconnect) return {};
    const auto body = ReadCatalog(env, connection, connectionType);
    JniOk(env);
    env->CallVoidMethod(connection, disconnect);
    if (!JniOk(env) || !body) return {};

    const auto json = env->FindClass("org/json/JSONObject");
    const auto makeJson = Method(env, json, "<init>", "(Ljava/lang/String;)V");
    const auto getSchema = Method(env, json, "getInt", "(Ljava/lang/String;)I");
    const auto optObject = Method(env, json, "optJSONObject", "(Ljava/lang/String;)Lorg/json/JSONObject;");
    const auto optString = Method(env, json, "optString", "(Ljava/lang/String;)Ljava/lang/String;");
    if (!makeJson || !getSchema || !optObject || !optString) return {};
    // UTF-8 catalog bytes can include non-ASCII labels unrelated to the video URL.
    const auto strings = env->FindClass("java/lang/String");
    const auto fromBytes = Method(env, strings, "<init>", "([BLjava/lang/String;)V");
    if (!fromBytes) return {};
    const auto bytes = env->NewByteArray(static_cast<jsize>(body->size()));
    if (!JniOk(env) || !bytes) return {};
    env->SetByteArrayRegion(bytes, 0, static_cast<jsize>(body->size()),
        reinterpret_cast<const jbyte*>(body->data()));
    if (!JniOk(env)) return {};
    const auto encoding = env->NewStringUTF("UTF-8");
    if (!JniOk(env) || !encoding) return {};
    const auto document = env->NewObject(strings, fromBytes, bytes, encoding);
    if (!JniOk(env) || !document) return {};
    const auto root = env->NewObject(json, makeJson, document);
    if (!JniOk(env) || !root) return {};
    const auto schema = env->NewStringUTF("schema");
    if (!JniOk(env) || !schema || env->CallIntMethod(root, getSchema, schema) != 1 || !JniOk(env)) return {};
    const auto videoKey = env->NewStringUTF("video");
    if (!JniOk(env) || !videoKey) return {};
    const auto video = env->CallObjectMethod(root, optObject, videoKey);
    if (!JniOk(env)) return {};
    if (!video) return std::string{};
    const auto urlKey = env->NewStringUTF("url");
    if (!JniOk(env) || !urlKey) return {};
    const auto raw = static_cast<jstring>(env->CallObjectMethod(video, optString, urlKey));
    const auto trim = Method(env, strings, "trim", "()Ljava/lang/String;");
    if (!trim || !raw) return {};
    const auto value = static_cast<jstring>(env->CallObjectMethod(raw, trim));
    const auto text = Text(env, value);
    if (!JniOk(env)) return {};
    if (text.empty() || text.size() > 2048) return std::string{};

    const auto protocol = Method(env, urlType, "getProtocol", "()Ljava/lang/String;");
    const auto host = Method(env, urlType, "getHost", "()Ljava/lang/String;");
    const auto port = Method(env, urlType, "getPort", "()I");
    const auto userInfo = Method(env, urlType, "getUserInfo", "()Ljava/lang/String;");
    const auto fragment = Method(env, urlType, "getRef", "()Ljava/lang/String;");
    if (!protocol || !host || !port || !userInfo || !fragment) return {};
    const auto media = env->NewObject(urlType, makeUrl, value);
    if (!JniOk(env) || !media) return std::string{};
    const auto scheme = Text(env, static_cast<jstring>(env->CallObjectMethod(media, protocol)));
    if (!JniOk(env) || scheme != "https") return std::string{};
    const auto hostname = Text(env, static_cast<jstring>(env->CallObjectMethod(media, host)));
    if (!JniOk(env) || hostname.empty()) return std::string{};
    const auto number = env->CallIntMethod(media, port);
    if (!JniOk(env) || (number != -1 && number != 443)) return std::string{};
    if (env->CallObjectMethod(media, userInfo) || !JniOk(env)) return std::string{};
    if (env->CallObjectMethod(media, fragment) || !JniOk(env)) return std::string{};
    return text;
}

struct Output {
    JavaVM* vm;
    jobject texture = nullptr, surface = nullptr;
    jfloatArray transform = nullptr;
    jmethodID releaseTexture = nullptr, releaseSurface = nullptr;
    jmethodID update = nullptr, timestamp = nullptr, matrix = nullptr;
    std::atomic<float> aspect{0.f};

    explicit Output(JavaVM* vm) : vm(vm) {}
    ~Output() {
        ThreadEnv thread(vm);
        auto* env = thread.Get();
        if (!env) return;
        if (surface) {
            env->CallVoidMethod(surface, releaseSurface);
            JniOk(env);
            env->DeleteGlobalRef(surface);
        }
        if (texture) {
            env->CallVoidMethod(texture, releaseTexture);
            JniOk(env);
            env->DeleteGlobalRef(texture);
        }
        if (transform) env->DeleteGlobalRef(transform);
    }

    bool Open(JNIEnv* env, GLuint id) {
        LocalFrame locals(env);
        if (!locals) return false;
        const auto textureType = env->FindClass("android/graphics/SurfaceTexture");
        const auto makeTexture = Method(env, textureType, "<init>", "(I)V");
        update = Method(env, textureType, "updateTexImage", "()V");
        timestamp = Method(env, textureType, "getTimestamp", "()J");
        matrix = Method(env, textureType, "getTransformMatrix", "([F)V");
        releaseTexture = Method(env, textureType, "release", "()V");
        if (!makeTexture || !update || !timestamp || !matrix || !releaseTexture) return false;
        const auto surfaceType = env->FindClass("android/view/Surface");
        const auto makeSurface = Method(env, surfaceType, "<init>", "(Landroid/graphics/SurfaceTexture;)V");
        releaseSurface = Method(env, surfaceType, "release", "()V");
        if (!makeSurface || !releaseSurface) return false;

        const auto consumer = env->NewObject(textureType, makeTexture, static_cast<jint>(id));
        if (!JniOk(env) || !consumer) return false;
        texture = env->NewGlobalRef(consumer);
        if (!JniOk(env) || !texture) {
            env->CallVoidMethod(consumer, releaseTexture);
            return false;
        }
        const auto producer = env->NewObject(surfaceType, makeSurface, consumer);
        if (!JniOk(env) || !producer) return false;
        surface = env->NewGlobalRef(producer);
        if (!JniOk(env) || !surface) {
            env->CallVoidMethod(producer, releaseSurface);
            return false;
        }
        const auto array = env->NewFloatArray(16);
        if (!JniOk(env) || !array) return false;
        transform = static_cast<jfloatArray>(env->NewGlobalRef(array));
        return JniOk(env) && transform;
    }
};

class Player {
    JNIEnv* env_;
    jobject player_ = nullptr;
    jclass type_ = nullptr;
    jmethodID make_ = nullptr, source_ = nullptr, surface_ = nullptr, prepare_ = nullptr;
    jmethodID loop_ = nullptr, volume_ = nullptr, width_ = nullptr, height_ = nullptr;
    jmethodID start_ = nullptr, pause_ = nullptr, release_ = nullptr, playing_ = nullptr;

public:
    explicit Player(JNIEnv* env) : env_(env) {}
    ~Player() { Close(); if (type_) env_->DeleteLocalRef(type_); }

    bool Open() {
        type_ = env_->FindClass("android/media/MediaPlayer");
        make_ = Method(env_, type_, "<init>", "()V");
        source_ = Method(env_, type_, "setDataSource", "(Ljava/lang/String;Ljava/util/Map;)V");
        surface_ = Method(env_, type_, "setSurface", "(Landroid/view/Surface;)V");
        prepare_ = Method(env_, type_, "prepare", "()V");
        loop_ = Method(env_, type_, "setLooping", "(Z)V");
        volume_ = Method(env_, type_, "setVolume", "(FF)V");
        width_ = Method(env_, type_, "getVideoWidth", "()I");
        height_ = Method(env_, type_, "getVideoHeight", "()I");
        start_ = Method(env_, type_, "start", "()V");
        pause_ = Method(env_, type_, "pause", "()V");
        release_ = Method(env_, type_, "release", "()V");
        playing_ = Method(env_, type_, "isPlaying", "()Z");
        return JniOk(env_) && make_ && source_ && surface_ && prepare_ && loop_ && volume_ &&
            width_ && height_ && start_ && pause_ && release_ && playing_;
    }

    bool Load(const std::string& url, jobject surface) {
        LocalFrame locals(env_);
        if (!locals) return false;
        const auto collections = env_->FindClass("java/util/Collections");
        if (!JniOk(env_) || !collections) return false;
        const auto singleton = env_->GetStaticMethodID(collections, "singletonMap",
            "(Ljava/lang/Object;Ljava/lang/Object;)Ljava/util/Map;");
        if (!JniOk(env_) || !singleton) return false;
        const auto key = env_->NewStringUTF("android-allow-cross-domain-redirect");
        if (!JniOk(env_) || !key) return false;
        const auto zero = env_->NewStringUTF("0");
        if (!JniOk(env_) || !zero) return false;
        const auto headers = env_->CallStaticObjectMethod(collections, singleton, key, zero);
        if (!JniOk(env_) || !headers) return false;
        const auto address = env_->NewStringUTF(url.c_str());
        if (!JniOk(env_) || !address) return false;
        const auto player = env_->NewObject(type_, make_);
        if (!JniOk(env_) || !player) return false;

        env_->CallVoidMethod(player, source_, address, headers);
        if (!env_->ExceptionCheck()) env_->CallVoidMethod(player, surface_, surface);
        if (!env_->ExceptionCheck()) env_->CallVoidMethod(player, prepare_);
        if (!env_->ExceptionCheck()) env_->CallVoidMethod(player, volume_, 0.f, 0.f);
        if (!env_->ExceptionCheck()) env_->CallVoidMethod(player, loop_, JNI_TRUE);
        if (JniOk(env_)) player_ = env_->NewGlobalRef(player);
        if (JniOk(env_) && player_) return true;
        env_->CallVoidMethod(player, release_);
        return false;
    }

    float Aspect() {
        const int width = env_->CallIntMethod(player_, width_);
        if (!JniOk(env_) || width <= 0) return 0.f;
        const int height = env_->CallIntMethod(player_, height_);
        return JniOk(env_) && height > 0 ? static_cast<float>(width) / height : 0.f;
    }
    bool Start() {
        env_->CallVoidMethod(player_, start_);
        return JniOk(env_);
    }
    bool Pause() {
        env_->CallVoidMethod(player_, pause_);
        return JniOk(env_);
    }
    bool Playing() {
        const bool playing = env_->CallBooleanMethod(player_, playing_) == JNI_TRUE;
        return JniOk(env_) && playing;
    }
    void Close() {
        if (!player_) return;
        env_->CallVoidMethod(player_, release_);
        JniOk(env_);
        env_->DeleteGlobalRef(player_);
        player_ = nullptr;
    }
};

class Playback {
    std::mutex mutex_;
    std::condition_variable wake_;
    std::shared_ptr<Output> requested_;
    Clock::time_point lastSeen_{};
    std::thread worker_;
    bool stopping_ = false;

    void Run(JavaVM* vm) {
        ThreadEnv thread(vm);
        auto* env = thread.Get();
        if (!env) return;
        Player player(env);
        if (!player.Open()) return;

        std::shared_ptr<Output> bound;
        bool playing = false;
        std::string url;
        Clock::time_point refreshAt{}, retryAt{}, releaseAt{};
        int missed = 0;
        const auto close = [&] {
            if (bound) bound->aspect.store(0.f);
            player.Close();
            bound.reset();
            playing = false;
            missed = 0;
        };

        while (true) {
            const auto now = Clock::now();
            std::shared_ptr<Output> target;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                if (stopping_) break;
                if (now - lastSeen_ >= visibilityTimeout) requested_.reset();
                target = requested_;
            }
            if (!target) {
                if (playing && !player.Pause()) close();
                playing = false;
                if (bound && now >= releaseAt) close();
                std::unique_lock<std::mutex> lock(mutex_);
                const auto requested = [&] { return stopping_ || requested_; };
                if (bound) wake_.wait_until(lock, releaseAt, requested);
                else wake_.wait(lock, requested);
                continue;
            }

            if (bound && bound != target) close();
            if (now >= refreshAt) {
                const auto next = CatalogVideo(env);
                refreshAt = Clock::now() + (next ? 60s : 20s);
                if (next && *next != url) {
                    close();
                    url = *next;
                    retryAt = {};
                }
            }
            if (!url.empty() && !bound && Clock::now() >= retryAt && Requested(target)) {
                if (player.Load(url, target->surface)) bound = target;
                retryAt = Clock::now() + 20s;
            }

            releaseAt = Clock::now() + 8s;
            if (bound && Requested(target)) {
                if (!playing) {
                    playing = player.Start();
                    missed = 0;
                    if (playing) bound->aspect.store(player.Aspect());
                    else close();
                } else if (player.Playing()) {
                    const float aspect = player.Aspect();
                    if (aspect > 0.f) bound->aspect.store(aspect);
                    missed = 0;
                } else if (++missed >= 3) {
                    close();
                    retryAt = Clock::now() + 20s;
                }
            }
            std::unique_lock<std::mutex> lock(mutex_);
            wake_.wait_for(lock, 750ms, [&] { return stopping_ || requested_ != target; });
        }
        close();
    }

    bool Requested(const std::shared_ptr<Output>& target) {
        std::lock_guard<std::mutex> lock(mutex_);
        return !stopping_ && requested_ == target && Clock::now() - lastSeen_ < visibilityTimeout;
    }

public:
    ~Playback() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopping_ = true;
        }
        wake_.notify_one();
        if (worker_.joinable()) worker_.join();
    }

    void Show(const std::shared_ptr<Output>& target) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (target) lastSeen_ = Clock::now();
        if (requested_ == target) return;
        requested_ = target;
        if (target && !worker_.joinable()) worker_ = std::thread(&Playback::Run, this, target->vm);
        wake_.notify_one();
    }
};

constexpr GLenum toggles[] = {GL_BLEND, GL_DEPTH_TEST, GL_STENCIL_TEST, GL_CULL_FACE,
    GL_SCISSOR_TEST, GL_RASTERIZER_DISCARD};
struct SavedState {
    GLint program, active, external, texture, sampler, vao, buffer, unpack, framebuffer, viewport[4];
    GLboolean mask[4], enabled[sizeof(toggles) / sizeof(toggles[0])];

    SavedState() {
        glGetIntegerv(GL_CURRENT_PROGRAM, &program);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_EXTERNAL_OES, &external);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
        glGetIntegerv(GL_SAMPLER_BINDING, &sampler);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &buffer);
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &framebuffer);
        glGetIntegerv(GL_VIEWPORT, viewport);
        glGetBooleanv(GL_COLOR_WRITEMASK, mask);
        for (std::size_t i = 0; i < sizeof(toggles) / sizeof(toggles[0]); ++i)
            enabled[i] = glIsEnabled(toggles[i]);
    }
    ~SavedState() {
        glUseProgram(program);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_EXTERNAL_OES, external);
        glBindTexture(GL_TEXTURE_2D, texture);
        glBindSampler(0, sampler);
        glActiveTexture(active);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, buffer);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, unpack);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, framebuffer);
        glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
        glColorMask(mask[0], mask[1], mask[2], mask[3]);
        for (std::size_t i = 0; i < sizeof(toggles) / sizeof(toggles[0]); ++i)
            if (enabled[i]) glEnable(toggles[i]); else glDisable(toggles[i]);
    }
};

GLuint Shader(GLenum kind, const char* code) {
    const auto shader = glCreateShader(kind);
    if (!shader) return 0;
    glShaderSource(shader, 1, &code, nullptr);
    glCompileShader(shader);
    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled) return shader;
    glDeleteShader(shader);
    return 0;
}

GLuint VideoProgram() {
    const auto vertex = Shader(GL_VERTEX_SHADER, R"(#version 100
attribute vec2 position;
uniform mat4 transform;
varying vec2 uv;
void main() {
    gl_Position = vec4(position, 0.0, 1.0);
    uv = (transform * vec4(position * 0.5 + 0.5, 0.0, 1.0)).xy;
})");
    const auto fragment = Shader(GL_FRAGMENT_SHADER, R"(#version 100
#extension GL_OES_EGL_image_external : require
precision mediump float;
uniform samplerExternalOES video;
varying vec2 uv;
void main() {
    gl_FragColor = vec4(texture2D(video, uv).rgb, 1.0);
})");
    GLuint program = 0;
    if (vertex && fragment) {
        program = glCreateProgram();
        if (program) {
            glAttachShader(program, vertex);
            glAttachShader(program, fragment);
            glBindAttribLocation(program, 0, "position");
            glLinkProgram(program);
            GLint linked = GL_FALSE;
            glGetProgramiv(program, GL_LINK_STATUS, &linked);
            if (!linked) {
                glDeleteProgram(program);
                program = 0;
            }
        }
    }
    if (vertex) glDeleteShader(vertex);
    if (fragment) glDeleteShader(fragment);
    return program;
}

void FilterTexture(GLenum target) {
    glTexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

struct Graphics {
    EGLContext context = EGL_NO_CONTEXT;
    std::shared_ptr<Output> output;
    GLuint external = 0, texture = 0, framebuffer = 0, vao = 0, buffer = 0, program = 0;
    GLint transform = -1;
    int width = 0, height = 0;
    jlong lastTimestamp = 0;
    float frameAspect = 0.f;
    Clock::time_point nextFrame{};
    bool used = false, showing = false, failed = false;

    void Reset(EGLContext current) {
        if (context != EGL_NO_CONTEXT && context == current) {
            glDeleteTextures(1, &external);
            glDeleteTextures(1, &texture);
            glDeleteFramebuffers(1, &framebuffer);
            glDeleteVertexArrays(1, &vao);
            glDeleteBuffers(1, &buffer);
            if (program) glDeleteProgram(program);
        }
        *this = {};
        context = current;
    }

    bool Open(JavaVM* vm, JNIEnv* env) {
        program = VideoProgram();
        if (!program) return false;
        SavedState saved;
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program, "video"), 0);
        transform = glGetUniformLocation(program, "transform");
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &buffer);
        glBindBuffer(GL_ARRAY_BUFFER, buffer);
        constexpr GLfloat positions[] = {-1.f, -1.f, 3.f, -1.f, -1.f, 3.f};
        glBufferData(GL_ARRAY_BUFFER, sizeof(positions), positions, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
        glGenTextures(1, &external);
        glBindTexture(GL_TEXTURE_EXTERNAL_OES, external);
        FilterTexture(GL_TEXTURE_EXTERNAL_OES);
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        FilterTexture(GL_TEXTURE_2D);
        glGenFramebuffers(1, &framebuffer);
        if (!external || !texture || !framebuffer || !vao || !buffer || transform < 0) return false;
        auto next = std::make_shared<Output>(vm);
        if (!next->Open(env, external)) return false;
        output = std::move(next);
        return true;
    }

    // Keep the offscreen copy bounded independently of the stream's decoded resolution.
    bool DrawTexture(float aspect, const GLfloat* matrix) {
        const int w = static_cast<int>(std::clamp(288.f * aspect + .5f, 1.f, 512.f));
        const int h = static_cast<int>(std::clamp(w / aspect + .5f, 1.f, 288.f));
        glActiveTexture(GL_TEXTURE0);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, framebuffer);
        if (width != w || height != h) {
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
            glBindTexture(GL_TEXTURE_2D, texture);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
            if (glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return false;
            width = w;
            height = h;
        }
        for (const auto cap : toggles) glDisable(cap);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glViewport(0, 0, width, height);
        glUseProgram(program);
        glBindVertexArray(vao);
        glBindSampler(0, 0);
        glBindTexture(GL_TEXTURE_EXTERNAL_OES, external);
        glUniformMatrix4fv(transform, 1, GL_FALSE, matrix);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        return true;
    }

    bool Update(JNIEnv* env, float aspect) {
        SavedState saved;
        env->CallVoidMethod(output->texture, output->update);
        if (!JniOk(env)) return false;
        const auto timestamp = env->CallLongMethod(output->texture, output->timestamp);
        if (!JniOk(env)) return false;
        if (!timestamp || timestamp == lastTimestamp) return true;

        env->CallVoidMethod(output->texture, output->matrix, output->transform);
        if (!JniOk(env)) return false;
        GLfloat matrix[16];
        env->GetFloatArrayRegion(output->transform, 0, 16, matrix);
        if (!JniOk(env) || !DrawTexture(aspect, matrix)) return false;
        lastTimestamp = timestamp;
        frameAspect = aspect;
        return true;
    }

    Frame Current(float aspect) const {
        return frameAspect > 0.f && frameAspect == aspect
            ? Frame{reinterpret_cast<ImTextureID>(static_cast<std::intptr_t>(texture)), frameAspect}
            : Frame{};
    }
};

Playback playback;
Graphics graphics;

} // namespace

Frame PanelFrame(JavaVM* vm) {
    const auto context = eglGetCurrentContext();
    if (!vm || context == EGL_NO_CONTEXT) return {};
    if (context != graphics.context) {
        playback.Show({});
        graphics.Reset(context);
    }
    if (graphics.failed) return {};
    graphics.used = true;
    const auto now = Clock::now();
    if (now >= graphics.nextFrame) {
        graphics.nextFrame = std::max(now + renderInterval / 2, graphics.nextFrame + renderInterval);
        thread_local ThreadEnv thread(vm);
        auto* env = thread.Get();
        if (!env) return {};
        if (!graphics.output && !graphics.Open(vm, env)) {
            graphics.Reset(context);
            graphics.failed = true;
            return {};
        }
        playback.Show(graphics.output);
        graphics.showing = true;
        const auto aspect = graphics.output->aspect.load();
        if (aspect <= 0.f) graphics.frameAspect = 0.f;
        else if (!graphics.Update(env, aspect)) {
            playback.Show({});
            graphics.Reset(context);
            graphics.nextFrame = now + 20s;
            return {};
        }
    }
    return graphics.output ? graphics.Current(graphics.output->aspect.load()) : Frame{};
}

void EndFrame() {
    if (!graphics.used && graphics.showing) {
        playback.Show({});
        graphics.showing = false;
        graphics.nextFrame = {};
    }
    graphics.used = false;
}

} // namespace lite_video
#endif
