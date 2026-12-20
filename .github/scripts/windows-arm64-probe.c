// Emit a Windows ARM64 object using the packaged LLVM C API. Keep the
// operands dynamic so code generation must use the binary128 helpers.
#include <llvm-c/Core.h>
#include <llvm-c/IRReader.h>
#include <llvm-c/TargetMachine.h>
#include <stdio.h>

int main(void) {
    const char *triple = "aarch64-w64-windows-gnu";
    const char ir[] =
        "define i32 @main(i32 %argc, ptr %argv) {\n"
        "  %input = zext i32 %argc to i128\n"
        "  %value = uitofp i128 %input to fp128\n"
        "  %sum = fadd fp128 %value, %value\n"
        "  %ratio = fdiv fp128 %sum, %value\n"
        "  %larger = fcmp ogt fp128 %ratio, %value\n"
        "  %integer = fptosi fp128 %ratio to i128\n"
        "  %equal = icmp eq i128 %integer, 2\n"
        "  %ok = and i1 %larger, %equal\n"
        "  %result = select i1 %ok, i32 42, i32 1\n"
        "  ret i32 %result\n"
        "}\n";
    LLVMInitializeAArch64TargetInfo();
    LLVMInitializeAArch64Target();
    LLVMInitializeAArch64TargetMC();
    LLVMInitializeAArch64AsmPrinter();

    LLVMContextRef context = LLVMContextCreate();
    LLVMMemoryBufferRef buffer = LLVMCreateMemoryBufferWithMemoryRangeCopy(
        ir, sizeof(ir) - 1, "arm64-probe");
    LLVMModuleRef module;
    LLVMTargetRef target;
    char *error = NULL;
    if (LLVMParseIRInContext(context, buffer, &module, &error) ||
        LLVMGetTargetFromTriple(triple, &target, &error)) {
        fprintf(stderr, "%s\n", error);
        return 1;
    }
    LLVMSetTarget(module, triple);
    LLVMTargetMachineRef machine = LLVMCreateTargetMachine(
        target, triple, "generic", "", LLVMCodeGenLevelNone, LLVMRelocPIC,
        LLVMCodeModelDefault);
    if (!machine)
        return 1;
    if (LLVMTargetMachineEmitToFile(machine, module, "probe.o", LLVMObjectFile, &error)) {
        fprintf(stderr, "%s\n", error);
        return 1;
    }
    LLVMDisposeTargetMachine(machine);
    LLVMDisposeModule(module);
    LLVMContextDispose(context);
    return 0;
}
