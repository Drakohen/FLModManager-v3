#pragma once

// FLMM 1.x searched each selector as consecutive lines, then appended after
// the last selector at the next blank line or section header.
inline int LegacyAppend(CStringArray& file, const CArray<MyCStringArray>& sections,
						const CStringArray& source, int times, int& completed)
{
	int cursor = 0;
	completed = 0;
	while (times <= 0 || completed < times)
	{
		for (int section = 0; section < sections.GetCount(); ++section)
		{
			const CStringArray& search = sections[section];
			int match = cursor;
			for (; match + search.GetCount() <= file.GetCount(); ++match)
			{
				int line = 0;
				while (line < search.GetCount() && file[match + line].CompareNoCase(search[line]) == 0)
					++line;
				if (line == search.GetCount())
					break;
			}
			if (match + search.GetCount() > file.GetCount())
				return section;
			cursor = match + 1;
		}

		while (cursor < file.GetCount() && !file[cursor].IsEmpty() && file[cursor][0] != '[')
			++cursor;
		file.InsertAt(cursor, &source);
		cursor += source.GetCount();
		++completed;
	}
	return -1;
}
