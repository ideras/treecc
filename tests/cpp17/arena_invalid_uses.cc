#include "arena_invalid_uses.h"
#include <memory>

void use(YYNODESTATE &state, intnum *borrowed)
{
	ptr<intnum> number = state.intnumCreate(1);
	ptr<expression> widened = number;
	number->num = borrowed->num + static_cast<bool>(widened);
#ifdef POINTER_FROM_NODE
	ptr<intnum> adopted(borrowed);
#endif
#ifdef ASSIGN_FROM_NODE
	number = borrowed;
#endif
#ifdef RELEASE_POINTER
	number.release();
#endif
#ifdef RESET_TO_NODE
	number.reset(borrowed);
#endif
#ifdef NARROW_POINTER
	ptr<intnum> narrowed = widened;
#endif
#ifdef UNIQUE_POINTER_FROM_POINTER
	std::unique_ptr<intnum> unique = std::move(number);
#endif
#ifdef COPY_STATE
	YYNODESTATE copy(state);
#endif
}
