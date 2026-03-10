<!--
Sync Impact Report
==================
Version change: [uninitialized] → 1.0.0
Created: 2026-03-10

This is the initial constitution for ft_ls project.

Modified principles: N/A (initial creation)
Added sections:
  - Core Principles (5 principles)
  - Standards Compliance Requirements
  - Development Workflow
  - Governance

Templates requiring updates:
  ✅ plan-template.md - Constitution Check section aligns with principles
  ✅ spec-template.md - Requirements sections align with functional requirements approach
  ✅ tasks-template.md - Task categorization supports test-driven development and standards compliance

Follow-up TODOs: None
-->

# ft_ls Constitution

## Core Principles

### I. POSIX Standards Compliance (NON-NEGOTIABLE)

The implementation MUST conform to Open Group Issue 8, IEEE Std 1003.1 specifications for the `ls` utility. Every option, output format, and behavior MUST match the standard exactly. Deviations are prohibited unless explicitly marked as extensions with clear documentation and opt-in flags.

**Rationale**: POSIX compliance ensures portability, predictability, and compatibility with existing scripts and tooling. Users expect standard behavior.

**Testing requirement**: All standard-mandated behaviors MUST have corresponding test cases referencing specific sections of IEEE Std 1003.1.

### II. Correctness Over Performance

Correctness and standards compliance take absolute precedence over optimization. All edge cases, error conditions, and boundary behaviors defined in the POSIX specification MUST be handled correctly. Performance optimization is secondary and MUST NOT compromise correctness.

**Rationale**: A fast but incorrect implementation is worthless. File system operations have complex edge cases (permissions, symbolic links, special files, race conditions) that must be handled correctly.

**Implementation rule**: Optimizations MUST be validated against the full test suite and MUST NOT change observable behavior.

### III. Test-First Development (NON-NEGOTIABLE)

Tests MUST be written before implementation. The development cycle is:

1. Write test cases based on POSIX specification requirements
2. Verify tests fail (red)
3. Implement minimal code to pass tests (green)
4. Refactor while maintaining passing tests
5. Repeat

**Rationale**: The POSIX specification provides clear requirements that can be directly translated into test cases. Test-first development ensures we implement exactly what the standard requires, nothing more, nothing less.

**Gate**: No implementation code may be merged without corresponding tests. Test coverage for POSIX-specified behaviors MUST be 100%.

### IV. Modular Architecture

The codebase MUST be organized into discrete, testable modules with clear responsibilities:

- **Argument parsing**: Options and operands per POSIX syntax
- **File system operations**: Stat, readdir, permissions checking
- **Sorting logic**: Various sort orders (-t, -S, -r, -U, -f)
- **Output formatting**: Column layout, long format, single column
- **Error handling**: Consistent stderr reporting per standard

Each module MUST be independently testable with clear input/output contracts.

**Rationale**: Modularity enables isolated testing of complex behaviors (e.g., multi-column layout algorithm) and makes the codebase maintainable as POSIX requirements evolve.

### V. Explicit Error Handling

All system call failures, permission errors, and invalid inputs MUST be handled explicitly with appropriate error messages written to stderr. The exit status MUST conform to POSIX requirements (0 for success, >0 for errors). Errors MUST NOT be silently ignored.

**Rationale**: POSIX specifies error handling requirements. Silent failures violate the standard and create debugging difficulties for users.

**Implementation rule**: Every system call MUST have explicit error checking. Error messages MUST include the filename/path that caused the error when applicable.

## Standards Compliance Requirements

### POSIX Specification Adherence

- All command-line options specified in IEEE Std 1003.1-2024 MUST be supported
- Output format MUST match the specification exactly (column widths, spacing, field order in long format)
- Sorting behavior MUST follow the collation sequence defined by LC_COLLATE
- Exit status codes MUST conform to the standard
- Behavior with symbolic links MUST match specification (-L, -H options)
- Handling of special files (block devices, character devices, FIFOs, sockets) MUST be correct

### Documentation Standards

- Each implemented option MUST reference the specific section of IEEE Std 1003.1 it satisfies
- Any extensions beyond POSIX MUST be clearly marked in documentation
- Known limitations or platform-specific behaviors MUST be documented

### Compatibility Testing

- Tests MUST verify behavior against reference implementations (GNU ls, BSD ls)
- Regression tests MUST be maintained for all bug fixes
- Cross-platform compatibility (Linux, BSD, macOS) MUST be validated where applicable

## Development Workflow

### Test Development Process

1. **Specification Analysis**: Identify requirement from POSIX standard
2. **Test Case Creation**: Write test(s) that verify the requirement
3. **Test Validation**: Run tests and confirm they fail (red state)
4. **Implementation**: Write minimal code to satisfy the test
5. **Verification**: Confirm tests pass (green state)
6. **Refactoring**: Improve code quality without changing behavior
7. **Documentation**: Update docs with standard section references

### Code Review Requirements

- All code changes MUST include tests
- Reviewers MUST verify POSIX compliance by checking referenced standard sections
- Changes affecting observable behavior MUST demonstrate equivalence with reference implementations
- Performance changes MUST include before/after benchmarks without correctness regression

### Quality Gates

- **Unit Tests**: All modules pass independent tests
- **Integration Tests**: Command-line invocation tests pass for all option combinations
- **Standards Tests**: POSIX-mandated behaviors verified
- **Regression Tests**: Previous bugs do not reappear
- **Static Analysis**: Code passes linter and static analyzer checks

## Governance

This constitution supersedes all other development practices and guidelines. All implementation decisions MUST be evaluated against these principles. When conflicts arise, the order of precedence is:

1. POSIX Standards Compliance (Principle I)
2. Correctness Over Performance (Principle II)
3. Test-First Development (Principle III)
4. Modular Architecture (Principle IV)
5. Explicit Error Handling (Principle V)

### Amendment Process

1. Proposed amendment MUST be documented with rationale
2. Amendment MUST be reviewed for impact on existing codebase
3. If approved, migration plan MUST be created for affected code
4. Version number MUST be updated per semantic versioning:
   - MAJOR: Changes to core principles or non-negotiable rules
   - MINOR: New principles or expanded requirements
   - PATCH: Clarifications or non-semantic refinements

### Compliance Verification

- All pull requests MUST demonstrate compliance with relevant principles
- Constitution violations MUST be flagged during code review
- Complexity that appears to violate principles MUST be explicitly justified with reference to POSIX requirements
- Regular audits SHOULD be conducted to ensure ongoing compliance

**Version**: 1.0.0 | **Ratified**: 2026-03-10 | **Last Amended**: 2026-03-10
