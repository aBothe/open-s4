/* AdvXmlBridge.cpp - see main\src\io\xml\AdvXmlBridge.h. Built for x86-windows-gnu with libc++. */
#include <list>
#include <string>

#include "AdvXMLParser.h"
#include "io/xml/AdvXmlBridge.h"

struct AdvXmlDocument {
    AdvXMLParser::Document *document;
    std::list<std::string> strings; /* the storage of the returned texts */

    const char *Keep(const std::string &text)
    {
        strings.push_back(text);
        return strings.back().c_str();
    }
};

namespace {

AdvXMLParser::Element *Library(const AdvXmlElement *element)
{
    return const_cast<AdvXMLParser::Element *>(reinterpret_cast<const AdvXMLParser::Element *>(element));
}

const AdvXmlElement *Opaque(const AdvXMLParser::Element &element)
{
    return reinterpret_cast<const AdvXmlElement *>(&element);
}

} /* namespace */

extern "C" AdvXmlDocument *AdvXml_Parse(const char *data, int size, int *errorLine)
{
    try {
        AdvXMLParser::Parser parser;
        AdvXmlDocument *result = new AdvXmlDocument;
        result->document = nullptr;
        try {
            result->document = parser.Parse(data, size);
        } catch (...) {
            delete result;
            throw;
        }
        if (errorLine != nullptr)
            *errorLine = 0;
        return result;
    } catch (const AdvXMLParser::ParsingException &exception) {
        if (errorLine != nullptr)
            *errorLine = exception.GetLine();
    } catch (...) {
        if (errorLine != nullptr)
            *errorLine = -1;
    }
    return nullptr;
}

extern "C" void AdvXml_Free(AdvXmlDocument *document)
{
    if (document == nullptr)
        return;
    delete document->document;
    delete document;
}

extern "C" const AdvXmlElement *AdvXml_Root(AdvXmlDocument *document)
{
    return Opaque(document->document->GetRoot());
}

extern "C" const AdvXmlElement *AdvXml_ChildAt(const AdvXmlElement *element, int index)
{
    const AdvXMLParser::Element &child = Library(element)->GetElement(static_cast<AdvXMLParser::Element::size_type>(index));
    return &child == &AdvXMLParser::Element::null ? nullptr : Opaque(child);
}

extern "C" const AdvXmlElement *AdvXml_Child(const AdvXmlElement *element, const char *name, int index)
{
    return Opaque(Library(element)->GetElement(name, static_cast<AdvXMLParser::Element::size_type>(index)));
}

extern "C" int AdvXml_Exists(const AdvXmlElement *element)
{
    return Library(element) != &AdvXMLParser::Element::null;
}

extern "C" const char *AdvXml_Name(AdvXmlDocument *document, const AdvXmlElement *element)
{
    return document->Keep(Library(element)->GetName());
}

extern "C" const char *AdvXml_Text(AdvXmlDocument *document, const AdvXmlElement *element)
{
    return document->Keep(Library(element)->GetValue());
}

extern "C" const char *AdvXml_Attribute(AdvXmlDocument *document, const AdvXmlElement *element, const char *name)
{
    return document->Keep(Library(element)->GetAttribute(name).GetValue());
}
